//---------------------------------------------------------------------------
// Filename: CommandDataManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandDataManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QStandardPaths>
#include <memory>

#include "src/console/CommandDataGenerator.h"
#include "src/core/Logging.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/server/Server.h"
#include "src/vanilla/VanillaJarDownloader.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
CommandDataManager& CommandDataManager::instance()
{
    static CommandDataManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void CommandDataManager::ensure(const Server& arg_server)
{
    if(m_shuttingDown.load(std::memory_order_relaxed)) return;

    //Only real release-style versions have a generator to run
    const QString version = arg_server.versionInfo().version;
    if(VersionUtils::numericParts(version).isEmpty()) return;

    //Failures aren't retried until restart; the console falls back
    const eState current = state(version);
    if(current == eState::LOADING || current == eState::GENERATING || current == eState::FAILED) return;
    if(current == eState::READY && m_trees.contains(version))
    {
        m_loadOrder.removeAll(version);
        m_loadOrder.append(version);
        return;
    }

    QString javaBinary = arg_server.javaBinary();
    if(javaBinary.trimmed().isEmpty()) javaBinary = JavaRuntimeManager::instance().bestRuntimeFor(version);
    const QString serverJar = arg_server.serverDir().filePath("server.jar");
    const bool isVanilla = (arg_server.flavorInfo().flavor == FlavorInfo::VANILLA);

    mf_startLoadCache(version, serverJar, javaBinary, isVanilla, true);
}

CommandDataManager::eState CommandDataManager::state(const QString& arg_version) const
{
    return m_states.value(arg_version, eState::NONE);
}

const CommandTree* CommandDataManager::tree(const QString& arg_version) const
{
    const auto it = m_trees.constFind(arg_version);
    return it == m_trees.constEnd() ? nullptr : &it.value();
}

QString CommandDataManager::cacheDir(const QString& arg_version)
{
    QString folder = arg_version;
    folder.replace(QRegularExpression("[^A-Za-z0-9._-]"), "_");
    return QDir(QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation))
        .filePath("command_data/" + folder);
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
CommandDataManager::CommandDataManager(QObject* argp_parent)
    : QObject(argp_parent) {}

CommandDataManager::~CommandDataManager()
{
    m_shuttingDown.store(true, std::memory_order_relaxed);
    for(const QPointer<QThread>& p_thread : std::as_const(m_loadThreads))
    {
        if(p_thread)
        {
            p_thread->requestInterruption();
            p_thread->wait();
        }
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void CommandDataManager::mf_startLoadCache(const QString& arg_version, const QString& arg_serverJar,
                                           const QString& arg_javaBinary, bool arg_isVanilla,
                                           bool arg_fallbackToGenerate)
{
    struct LoadResult
    {
        CommandTree tree;
        bool ok = false;
        bool missing = false;
        QString error;
    };

    const QString dirPath = cacheDir(arg_version);
    auto p_result = std::make_shared<LoadResult>();
    mf_setState(arg_version, eState::LOADING);

    QThread* p_thread = QThread::create([dirPath, p_result]()
    {
        const QDir dir(dirPath);
        QFile commands(dir.filePath("commands.json"));
        if(!commands.open(QIODevice::ReadOnly))
        {
            p_result->missing = true;
            return;
        }

        if(QThread::currentThread()->isInterruptionRequested()) return;

        const QByteArray commandsJson = commands.readAll();
        QFile registries(dir.filePath("registries.json"));
        const QByteArray registriesJson = registries.open(QIODevice::ReadOnly) ? registries.readAll() : QByteArray();

        if(QThread::currentThread()->isInterruptionRequested()) return;
        p_result->ok = p_result->tree.load(commandsJson, registriesJson, &p_result->error);
    });

    QObject::connect(p_thread, &QThread::finished, p_thread, &QObject::deleteLater);
    QObject::connect(p_thread, &QThread::finished, this,
                     [this, arg_version, arg_serverJar, arg_javaBinary, arg_isVanilla, arg_fallbackToGenerate, p_result]()
    {
        if(m_shuttingDown.load(std::memory_order_relaxed)) return;

        if(p_result->ok)
        {
            mf_insertTree(arg_version, std::move(p_result->tree));
            mf_setState(arg_version, eState::READY);
            return;
        }

        if(!p_result->missing && !p_result->error.isEmpty())
            qCWarning(SERVER) << "Cached command data for" << arg_version << "is unusable:" << p_result->error;

        if(!arg_fallbackToGenerate)
        {
            mf_setState(arg_version, eState::FAILED);
            return;
        }

        mf_setState(arg_version, eState::GENERATING);
        if(arg_isVanilla && QFile::exists(arg_serverJar))
            mf_generate(arg_version, arg_serverJar, arg_javaBinary);
        else
            mf_downloadVanillaThenGenerate(arg_version, arg_javaBinary);
    });

    m_loadThreads.removeAll(nullptr);
    m_loadThreads.append(p_thread);
    p_thread->setObjectName("Command data load");
    p_thread->start();
}

void CommandDataManager::mf_insertTree(const QString& arg_version, CommandTree&& arg_tree)
{
    //Each version's tree can be large; evict LRU beyond MAX_RESIDENT_VERSIONS
    m_trees.insert(arg_version, std::move(arg_tree));
    m_loadOrder.removeAll(arg_version);
    m_loadOrder.append(arg_version);
    while(m_loadOrder.size() > MAX_RESIDENT_VERSIONS)
    {
        const QString evicted = m_loadOrder.takeFirst();
        m_trees.remove(evicted);
        m_states.remove(evicted);
    }
}

void CommandDataManager::mf_generate(const QString& arg_version, const QString& arg_jarPath, const QString& arg_javaBinary)
{
    const QString workDir = QDir(cacheDir(arg_version)).filePath("generator");
    CommandDataGenerator* p_generator = new CommandDataGenerator(this);

    QObject::connect(p_generator, &CommandDataGenerator::finished, this,
                     [this, arg_version, workDir, p_generator](const QString& arg_commands, const QString& arg_registries)
    {
        //Keep only the two reports; the generator output is large
        const QDir dir(cacheDir(arg_version));
        QFile::remove(dir.filePath("commands.json"));
        QFile::remove(dir.filePath("registries.json"));
        if(!QFile::copy(arg_commands, dir.filePath("commands.json"))
           || (!arg_registries.isEmpty() && !QFile::copy(arg_registries, dir.filePath("registries.json"))))
            qCWarning(SERVER) << "Couldn't store command data in" << dir.absolutePath();
        QDir(workDir).removeRecursively();
        QDir(dir.filePath("jar")).removeRecursively();
        p_generator->deleteLater();

        mf_startLoadCache(arg_version, {}, {}, false, false);
    });

    QObject::connect(p_generator, &CommandDataGenerator::failed, this,
                     [this, arg_version, workDir, p_generator]()
    {
        QDir(workDir).removeRecursively();
        QDir(QDir(cacheDir(arg_version)).filePath("jar")).removeRecursively();
        p_generator->deleteLater();
        mf_setState(arg_version, eState::FAILED);
    });

    p_generator->generate(arg_jarPath, workDir, arg_javaBinary);
}

void CommandDataManager::mf_downloadVanillaThenGenerate(const QString& arg_version, const QString& arg_javaBinary)
{
    const QDir jarDir(QDir(cacheDir(arg_version)).filePath("jar"));
    if(!jarDir.mkpath("."))
    {
        qCWarning(SERVER) << "Couldn't create a folder for command data:" << jarDir.absolutePath();
        mf_setState(arg_version, eState::FAILED);
        return;
    }

    VanillaJarDownloader* p_downloader = new VanillaJarDownloader(this);
    QObject::connect(p_downloader, &FlavorJarDownloader_Base::jarDownloaded, this,
                     [this, arg_version, arg_javaBinary, jarDir, p_downloader]()
    {
        p_downloader->deleteLater();
        mf_generate(arg_version, jarDir.filePath("server.jar"), arg_javaBinary);
    });

    QObject::connect(p_downloader, &FlavorJarDownloader_Base::jarDownloadFailed, this,
                     [this, arg_version, p_downloader](const QString& arg_reason)
    {
        p_downloader->deleteLater();
        qCWarning(SERVER) << "Couldn't download vanilla jar for command data:" << arg_reason;
        mf_setState(arg_version, eState::FAILED);
    });

    p_downloader->download({arg_version, jarDir, FlavorInfo{}, arg_javaBinary});
}

void CommandDataManager::mf_setState(const QString& arg_version, eState arg_state)
{
    m_states.insert(arg_version, arg_state);
    emit stateChanged(arg_version);
}
