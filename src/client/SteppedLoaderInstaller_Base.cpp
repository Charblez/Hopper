//---------------------------------------------------------------------------
// Filename: SteppedLoaderInstaller_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SteppedLoaderInstaller_Base.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>

#include "GamePaths.h"
#include "LoaderInstallSteps.h"
#include "src/core/JsonUtils.h"
#include "src/mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define INSTALLED_FILE "loader.json"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QList<SteppedLoaderInstaller_Base*> s_queue;

    //Versions become folder names, and packs can name any version they like
    bool sf_isPlainVersion(const QString& arg_version)
    {
        static const QRegularExpression pattern("\\A[A-Za-z0-9][A-Za-z0-9 ._+-]*\\z");
        return pattern.match(arg_version).hasMatch();
    }
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
SteppedLoaderInstaller_Base::SteppedLoaderInstaller_Base(const QString& arg_displayName, QObject* argp_parent)
    : LoaderInstaller_Base(argp_parent), m_displayName(arg_displayName), mp_steps(new LoaderInstallSteps(this))
{
    QObject::connect(mp_steps, &LoaderInstallSteps::failed, this, [this](const QString& arg_reason)
    {
        mf_leaveQueue();
        emit failed(tr("%1 couldn't be installed: %2").arg(m_displayName, arg_reason));
    });
}

SteppedLoaderInstaller_Base::~SteppedLoaderInstaller_Base() { mf_leaveQueue(); }

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void SteppedLoaderInstaller_Base::install(const LoaderInstallRequest& arg_request)
{
    cancel();
    m_request = arg_request;
    m_loaderVersion.clear();
    s_queue.append(this);
    if(s_queue.first() == this)
        QMetaObject::invokeMethod(this, &SteppedLoaderInstaller_Base::mf_begin, Qt::QueuedConnection);
    else emit statusChanged(tr("Waiting for another loader to finish installing"));
}

void SteppedLoaderInstaller_Base::cancel()
{
    mp_steps->cancel();
    mf_leaveQueue();
}

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
bool SteppedLoaderInstaller_Base::mf_useLoader(const QString& arg_loaderVersion)
{
    m_loaderVersion = arg_loaderVersion;
    if(!sf_isPlainVersion(arg_loaderVersion))
    {
        mp_steps->fail(tr("\"%1\" isn't a loader version. Choose another one.").arg(arg_loaderVersion));
        return true;
    }

    const QJsonObject profile = mf_installedProfile();
    if(profile.isEmpty()) return false;
    mf_end(profile);
    return true;
}

void SteppedLoaderInstaller_Base::mf_complete(const QJsonObject& arg_profile, const QStringList& arg_files)
{
    QString error;
    const QJsonObject installed{{"profile", arg_profile}, {"files", QJsonArray::fromStringList(arg_files)}};
    if(!mf_dir().mkpath(".") || !JsonUtils::writeObject(mf_dir().filePath(INSTALLED_FILE), installed, &error))
    {
        mp_steps->fail(tr("Couldn't save the profile in %1. Check that Hopper may write there. %2")
                           .arg(mf_dir().absolutePath(), error).trimmed());
        return;
    }
    mf_end(arg_profile);
}

QDir SteppedLoaderInstaller_Base::mf_dir() const
{
    return QDir(GamePaths::versions().filePath(mf_folderName(m_loaderVersion)));
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void SteppedLoaderInstaller_Base::mf_begin()
{
    if(m_running || s_queue.value(0) != this) return;
    m_running = true;

    mp_steps->start(m_request.javaPath, [this]()
    {
        if(!sf_isPlainVersion(m_request.gameVersion))
        {
            mp_steps->fail(tr("\"%1\" isn't a Minecraft version. Choose another one.").arg(m_request.gameVersion));
            return;
        }
        if(m_request.loaderVersion.isEmpty() || !mf_useLoader(m_request.loaderVersion)) mf_start();
    });
}

void SteppedLoaderInstaller_Base::mf_leaveQueue()
{
    m_running = false;
    if(!s_queue.removeOne(this) || s_queue.isEmpty()) return;
    QMetaObject::invokeMethod(s_queue.first(), &SteppedLoaderInstaller_Base::mf_begin, Qt::QueuedConnection);
}

void SteppedLoaderInstaller_Base::mf_end(const QJsonObject& arg_profile)
{
    mp_steps->finish();
    mf_leaveQueue();
    emit installed(arg_profile, m_loaderVersion);
}

QJsonObject SteppedLoaderInstaller_Base::mf_installedProfile() const
{
    QFile file(mf_dir().filePath(INSTALLED_FILE));
    if(!file.open(QIODevice::ReadOnly)) return {};

    const QJsonObject installed = QJsonDocument::fromJson(file.readAll()).object();
    for(const QString& path : JsonUtils::stringListFromValue(installed.value("files")))
    {
        const QString library = ZipArchive::safeJoin(GamePaths::libraries().absolutePath(), path);
        if(library.isEmpty() || !QFile::exists(library)) return {};
    }
    const QJsonObject profile = installed.value("profile").toObject();
    return profile.value("inheritsFrom").toString() == m_request.gameVersion ? profile : QJsonObject();
}
