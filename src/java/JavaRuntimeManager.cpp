//---------------------------------------------------------------------------
// Filename: JavaRuntimeManager.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "JavaRuntimeManager.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFileInfo>
#include <QThread>
#include <QUrl>

#include "src/core/Logging.h"
#include "src/java/JavaRuntimeDiscovery.h"
#include "src/java/SystemMemory.h"
#include "src/version/VersionUtils.h"

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
JavaRuntimeManager& JavaRuntimeManager::instance()
{
    static JavaRuntimeManager instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void JavaRuntimeManager::rescan()
{
    if(m_scanning || m_shuttingDown.load(std::memory_order_relaxed)) return;
    m_scanning = true;
    emit scanningChanged();

    //Each candidate is launched to read its version, which can take seconds.
    //The manager is a singleton, so it outlives the worker.
    QThread* p_thread = QThread::create([this]()
    {
        const QList<JavaRuntimeInfo> runtimes = JavaRuntimeDiscovery::installedRuntimes();
        if(m_shuttingDown.load(std::memory_order_relaxed) || QThread::currentThread()->isInterruptionRequested())
            return;
        QMetaObject::invokeMethod(this, [this, runtimes]()
        {
            //Keep custom runtimes the user added
            QList<JavaRuntimeInfo> merged = runtimes;
            for(const JavaRuntimeInfo& runtime : m_runtimeListModel.runtimes())
            {
                if(runtime.source == "Custom" && !merged.contains(runtime)) merged.append(runtime);
            }

            m_runtimeListModel.setRuntimes(merged);
            m_scanning = false;
            emit scanningChanged();
        }, Qt::QueuedConnection);
    });

    QObject::connect(p_thread, &QThread::finished, p_thread, &QObject::deleteLater);
    p_thread->setObjectName("Java discovery");
    mp_scanThread = p_thread;
    p_thread->start();
}

void JavaRuntimeManager::addCustomRuntime(const QString& arg_path)
{
    if(m_shuttingDown.load(std::memory_order_relaxed)) return;
    //File dialogs hand QML a file URL
    const QUrl url(arg_path);
    const QString localPath = url.isLocalFile() ? url.toLocalFile() : arg_path;
    const QString path = QDir::toNativeSeparators(QFileInfo(localPath).absoluteFilePath());
    if(mf_find(path))
    {
        emit customRuntimeAdded(path);
        return;
    }

    QThread* p_thread = QThread::create([this, path]()
    {
        const QString version = JavaRuntimeDiscovery::versionOf(path);
        if(m_shuttingDown.load(std::memory_order_relaxed) || QThread::currentThread()->isInterruptionRequested())
            return;
        QMetaObject::invokeMethod(this, [this, path, version]()
        {
            if(version.isEmpty())
            {
                emit customRuntimeRejected(path, tr("That file isn't a working Java executable."));
                return;
            }

            if(!mf_find(path))
                m_runtimeListModel.addRuntime({path, version, JavaRuntimeDiscovery::majorVersionOf(version), "Custom"});
            emit customRuntimeAdded(path);
        }, Qt::QueuedConnection);
    });

    QObject::connect(p_thread, &QThread::finished, p_thread, &QObject::deleteLater);
    p_thread->setObjectName("Java check");
    m_checkThreads.removeAll(nullptr);
    m_checkThreads.append(p_thread);
    p_thread->start();
}

int JavaRuntimeManager::requiredJavaMajor(const QString& arg_minecraftVersion)
{
    const QList<int> parts = VersionUtils::numericParts(arg_minecraftVersion);
    if(parts.size() < 2) return -1;

    //Year-based releases (26.1 onward) need Java 25
    if(parts[0] >= 26) return 25;

    const int minor = parts[1];
    const int patch = parts.value(2);
    if(minor > 20 || (minor == 20 && patch >= 5)) return 21;
    if(minor >= 18) return 17;
    if(minor == 17) return 16;
    return 8;
}

int JavaRuntimeManager::majorVersionOf(const QString& arg_path) const
{
    const JavaRuntimeInfo* p_runtime = mf_find(arg_path);
    return p_runtime ? p_runtime->majorVersion : -1;
}

QString JavaRuntimeManager::compatibilityWarning(const QString& arg_path,
                                                 const QString& arg_minecraftVersion) const
{
    const int required = requiredJavaMajor(arg_minecraftVersion);
    const int major = majorVersionOf(arg_path);
    if(required < 0 || major < 0 || major >= required) return {};

    return tr("Minecraft %1 needs Java %2 or newer, but this runtime is Java %3.")
        .arg(arg_minecraftVersion).arg(required).arg(major);
}

QString JavaRuntimeManager::bestRuntimeFor(const QString& arg_minecraftVersion) const
{
    const int required = requiredJavaMajor(arg_minecraftVersion);
    if(required < 0 || majorVersionOf("java") >= required) return {};

    //Closest compatible version is least likely to break older mods
    const JavaRuntimeInfo* p_best = nullptr;
    for(const JavaRuntimeInfo& runtime : m_runtimeListModel.runtimes())
    {
        if(runtime.majorVersion < required) continue;
        if(!p_best || runtime.majorVersion < p_best->majorVersion) p_best = &runtime;
    }

    if(p_best) qCDebug(SERVER) << "Using" << p_best->label() << "for Minecraft" << arg_minecraftVersion;
    return p_best ? p_best->path : QString();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
JavaRuntimeListModel* JavaRuntimeManager::runtimeListModel() { return &m_runtimeListModel; }
int JavaRuntimeManager::installedMemoryMb() const { return SystemMemory::installedMb(); }
bool JavaRuntimeManager::scanning() const { return m_scanning; }

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
JavaRuntimeManager::JavaRuntimeManager(QObject* argp_parent)
    : QObject(argp_parent), m_runtimeListModel(this) {}

JavaRuntimeManager::~JavaRuntimeManager()
{
    m_shuttingDown.store(true, std::memory_order_relaxed);
    //Workers post their results here, so they can't outlive the manager
    if(mp_scanThread)
    {
        mp_scanThread->requestInterruption();
        mp_scanThread->wait();
    }
    for(const QPointer<QThread>& p_thread : std::as_const(m_checkThreads))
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
const JavaRuntimeInfo* JavaRuntimeManager::mf_find(const QString& arg_path) const
{
    //Empty settings mean the PATH default
    const QString path = arg_path.trimmed().isEmpty() ? QStringLiteral("java") : arg_path.trimmed();
    const QList<JavaRuntimeInfo>& runtimes = m_runtimeListModel.runtimes();
    for(const JavaRuntimeInfo& runtime : runtimes)
    {
        if(runtime.path == path) return &runtime;
    }

    //Same executable spelled differently
    const QString key = JavaRuntimeDiscovery::runtimeKey(path);
    for(const JavaRuntimeInfo& runtime : runtimes)
    {
        if(JavaRuntimeDiscovery::runtimeKey(runtime.path) == key) return &runtime;
    }
    return nullptr;
}
