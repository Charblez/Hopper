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

#include "src/console/CommandDataGenerator.h"
#include "src/core/Logging.h"
#include "src/java/JavaRuntimeManager.h"
#include "src/server/Server.h"
#include "src/vanilla/VanillaJarDownloader.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_RESIDENT_VERSIONS 3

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
    //Only real release-style versions have a generator to run
    const QString version = arg_server.versionInfo().version;
    if(VersionUtils::numericParts(version).isEmpty()) return;

    //Failures aren't retried until restart; the console falls back
    const eState current = state(version);
    if(current == eState::GENERATING || current == eState::FAILED) return;
    if(current == eState::READY && m_trees.contains(version)) return;

    if(mf_loadCache(version))
    {
        mf_setState(version, eState::READY);
        return;
    }

    //The data generator needs a Java new enough for the version
    QString javaBinary = arg_server.javaBinary();
    if(javaBinary.trimmed().isEmpty()) javaBinary = JavaRuntimeManager::instance().bestRuntimeFor(version);

    //Vanilla servers can use their own jar; others need vanilla's
    const QString serverJar = arg_server.serverDir().filePath("server.jar");
    mf_setState(version, eState::GENERATING);
    if(arg_server.flavorInfo().flavor == FlavorInfo::VANILLA && QFile::exists(serverJar))
        mf_generate(version, serverJar, javaBinary);
    else
        mf_downloadVanillaThenGenerate(version, javaBinary);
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

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool CommandDataManager::mf_loadCache(const QString& arg_version)
{
    const QDir dir(cacheDir(arg_version));
    QFile commands(dir.filePath("commands.json"));
    if(!commands.open(QIODevice::ReadOnly)) return false;

    QFile registries(dir.filePath("registries.json"));
    const QByteArray registriesJson = registries.open(QIODevice::ReadOnly) ? registries.readAll() : QByteArray();

    CommandTree tree;
    QString error;
    if(!tree.load(commands.readAll(), registriesJson, &error))
    {
        qCWarning(SERVER) << "Cached command data for" << arg_version << "is unusable:" << error;
        return false;
    }

    //Each version's tree is several megabytes; keep the recent few
    m_trees.insert(arg_version, tree);
    m_loadOrder.removeAll(arg_version);
    m_loadOrder.append(arg_version);
    while(m_loadOrder.size() > MAX_RESIDENT_VERSIONS)
    {
        const QString evicted = m_loadOrder.takeFirst();
        m_trees.remove(evicted);
        m_states.remove(evicted);
    }
    return true;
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

        mf_setState(arg_version, mf_loadCache(arg_version) ? eState::READY : eState::FAILED);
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
