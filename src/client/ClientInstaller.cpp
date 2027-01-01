//---------------------------------------------------------------------------
// Filename: ClientInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientInstaller.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QThread>
#include <memory>

#include "AssetIndex.h"
#include "GamePaths.h"
#include "LoaderInstaller_Base.h"
#include "../core/JsonUtils.h"
#include "../core/Logging.h"
#include "../mods/ZipArchive.h"
#include "../vanilla/VanillaManifestHandler.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define ASSETS_URL "https://resources.download.minecraft.net/"
#define MANIFEST_FILE "version_manifest_v2.json"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    QString s_manifestUrl;
    QString s_assetsUrl;

    QJsonObject sf_readObject(const QString& arg_path)
    {
        QFile file(arg_path);
        return file.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(file.readAll()).object() : QJsonObject();
    }
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ClientInstaller::ClientInstaller(QObject* argp_parent) : QObject(argp_parent)
{
    QObject::connect(&m_downloader, &GameFileDownloader::progress, this, &ClientInstaller::progress);
    QObject::connect(&m_downloader, &GameFileDownloader::failed, this, &ClientInstaller::mf_onDownloadFailed);
    QObject::connect(&m_downloader, &GameFileDownloader::finished, this, [this]()
    {
        //The step after may start another download
        const std::function<void()> next = m_next;
        next();
    });

    QObject::connect(&m_javaInstaller, &JavaRuntimeInstaller::progress, this, &ClientInstaller::progress);
    QObject::connect(&m_javaInstaller, &JavaRuntimeInstaller::failed, this, &ClientInstaller::mf_fail);
    QObject::connect(&m_javaInstaller, &JavaRuntimeInstaller::finished, this, &ClientInstaller::mf_useJava);
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ClientInstaller::start(const ClientInstallRequest& arg_request)
{
    cancel();
    m_request = arg_request;
    m_installation = {};
    m_loaderReused = false;
    m_installation.flavorInfo = arg_request.flavorInfo;
    if(mf_versionPath().isEmpty())
    {
        mf_fail(tr("%1 isn't a Minecraft version.").arg(m_request.gameVersion));
        return;
    }

    m_installation.profile = VersionProfile::fromJson(sf_readObject(mf_versionPath()));
    if(m_installation.profile.isValid()) mf_installGame();
    else mf_findVersion();
}

void ClientInstaller::cancel()
{
    ++m_run;
    m_downloader.cancel();
    m_javaInstaller.cancel();
    if(!mp_loaderInstaller) return;
    mp_loaderInstaller->disconnect(this);
    mp_loaderInstaller->cancel();
    mp_loaderInstaller->deleteLater();
    mp_loaderInstaller.clear();
}

void ClientInstaller::setSources(const QString& arg_manifestUrl, const QString& arg_assetsUrl)
{
    s_manifestUrl = arg_manifestUrl;
    s_assetsUrl = arg_assetsUrl;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ClientInstaller::mf_findVersion()
{
    emit statusChanged(tr("Finding Minecraft %1").arg(m_request.gameVersion));

    //An old copy may not list this version yet
    const QString path = GamePaths::versions().filePath(MANIFEST_FILE);
    QFile::remove(path);
    mf_download({{s_manifestUrl.isEmpty() ? VanillaManifestHandler::manifestUrl() : s_manifestUrl, path, {}, -1}},
                [this]() { mf_downloadVersion(); });
}

void ClientInstaller::mf_downloadVersion()
{
    const QJsonArray versions = sf_readObject(GamePaths::versions().filePath(MANIFEST_FILE)).value("versions").toArray();
    for(const QJsonValue& value : versions)
    {
        const QJsonObject version = value.toObject();
        if(version.value("id").toString() != m_request.gameVersion) continue;

        //Only an unreadable copy gets here, which has to go if Mojang gives no
        //hash that shows it is broken
        QFile::remove(mf_versionPath());
        mf_download({{version.value("url").toString(), mf_versionPath(),
                      version.value("sha1").toString().toLatin1(), -1}}, [this]() { mf_readVersion(); });
        return;
    }
    mf_fail(tr("Mojang doesn't list Minecraft %1. Choose another version.").arg(m_request.gameVersion));
}

void ClientInstaller::mf_readVersion()
{
    m_installation.profile = VersionProfile::fromJson(sf_readObject(mf_versionPath()));
    if(m_installation.profile.isValid()) mf_installGame();
    else mf_fail(tr("Mojang's file for Minecraft %1 can't be read. Try again later.").arg(m_request.gameVersion));
}

void ClientInstaller::mf_installGame()
{
    emit statusChanged(tr("Preparing Minecraft %1").arg(m_request.gameVersion));
    const VersionProfile& profile = m_installation.profile;
    if(profile.clientJar.path.isEmpty())
    {
        mf_fail(tr("Mojang has no game download for Minecraft %1. Choose another version.").arg(m_request.gameVersion));
        return;
    }

    QList<GameFile> files;
    if(!mf_addFile(files, GamePaths::versions(), profile.clientJar)) return;
    m_installation.clientJarPath = files.first().path;

    for(const ProfileFile& file : {profile.assetIndex, profile.loggingConfig})
    {
        if(!file.path.isEmpty() && !mf_addFile(files, GamePaths::assets(), file)) return;
    }
    if(mf_addLibraries(files)) mf_download(files, [this]() { mf_installAssets(); });
}

void ClientInstaller::mf_installAssets()
{
    if(m_installation.profile.assetIndex.path.isEmpty())
    {
        mf_installJava();
        return;
    }

    emit statusChanged(tr("Preparing sounds and languages"));
    AssetIndex index;
    QString error;
    if(!index.load(m_installation.profile.assetIndexId, &error))
    {
        mf_fail(error);
        return;
    }
    mf_download(index.files(s_assetsUrl.isEmpty() ? QString(ASSETS_URL) : s_assetsUrl), [this, index]()
    {
        if(index.needsCopies()) mf_copyAssets(index);
        else mf_installJava();
    });
}

void ClientInstaller::mf_copyAssets(const AssetIndex& arg_index)
{
    const auto p_error = std::make_shared<QString>();
    QThread* p_thread = QThread::create([arg_index, p_error]() { arg_index.writeCopies(p_error.get()); });
    QObject::connect(p_thread, &QThread::finished, p_thread, &QObject::deleteLater);
    QObject::connect(p_thread, &QThread::finished, this, [this, p_error, run = m_run]()
    {
        if(run != m_run) return;
        if(p_error->isEmpty()) mf_installJava();
        else mf_fail(*p_error);
    });
    p_thread->setObjectName("Asset copies");
    p_thread->start();
}

void ClientInstaller::mf_installJava()
{
    if(!m_request.javaPath.isEmpty())
    {
        mf_useJava(m_request.javaPath);
        return;
    }
    emit statusChanged(tr("Preparing Java %1").arg(m_installation.profile.javaMajor));
    m_javaInstaller.start(m_installation.profile.javaComponent, m_installation.profile.javaMajor);
}

void ClientInstaller::mf_useJava(const QString& arg_javaPath)
{
    m_installation.javaPath = arg_javaPath;
    if(m_request.flavorInfo.flavor == FlavorInfo::VANILLA)
    {
        mf_finish();
        return;
    }

    const QString loader = m_request.flavorInfo.loader;
    const QJsonObject known = loader.isEmpty() ? QJsonObject() : sf_readObject(mf_loaderProfilePath(loader));
    m_loaderReused = !known.isEmpty();
    if(m_loaderReused) mf_mergeLoader(known, loader);
    else mf_installLoader();
}

void ClientInstaller::mf_installLoader()
{
    const QString name = m_request.flavorInfo.flavorString();
    LoaderInstaller_Base* p_installer = LoaderInstaller_Base::create(m_request.flavorInfo.flavor, this);
    if(!p_installer)
    {
        mf_fail(tr("Hopper can't make %1 clients. Choose another mod loader.").arg(name));
        return;
    }

    emit statusChanged(tr("Installing %1").arg(name));
    mp_loaderInstaller = p_installer;
    QObject::connect(p_installer, &LoaderInstaller_Base::statusChanged, this, &ClientInstaller::statusChanged);
    QObject::connect(p_installer, &LoaderInstaller_Base::progress, this, &ClientInstaller::progress);
    QObject::connect(p_installer, &LoaderInstaller_Base::failed, this, &ClientInstaller::mf_fail);
    QObject::connect(p_installer, &LoaderInstaller_Base::installed, this,
                     [this, p_installer](const QJsonObject& arg_profile, const QString& arg_version)
    {
        p_installer->deleteLater();
        mp_loaderInstaller.clear();

        const QString path = mf_loaderProfilePath(arg_version);
        QString error;
        if(path.isEmpty() || !JsonUtils::writeObject(path, arg_profile, &error))
        {
            mf_fail(tr("Couldn't save the profile of %1 %2: %3").arg(m_request.flavorInfo.flavorString(), arg_version, error));
            return;
        }
        mf_mergeLoader(arg_profile, arg_version);
    });

    p_installer->install({m_request.gameVersion, m_request.flavorInfo.loader,
                          m_installation.clientJarPath, m_installation.javaPath});
}

void ClientInstaller::mf_mergeLoader(const QJsonObject& arg_json, const QString& arg_version)
{
    const QString name = m_request.flavorInfo.flavorString();
    const VersionProfile loader = VersionProfile::fromJson(arg_json);
    if(!loader.isValid())
    {
        mf_fail(tr("The launch profile of %1 %2 can't be read. Choose another version of it.").arg(name, arg_version));
        return;
    }
    m_installation.flavorInfo.loader = arg_version;

    //A damaged file can send a reused profile back here, so start from Mojang's
    const VersionProfile base = VersionProfile::fromJson(sf_readObject(mf_versionPath()));
    m_installation.profile = VersionProfile::merged(base, loader);

    emit statusChanged(tr("Preparing %1 %2").arg(name, arg_version));
    QList<GameFile> files;
    if(mf_addLibraries(files)) mf_download(files, [this]() { mf_finish(); });
}

void ClientInstaller::mf_finish()
{
    qCInfo(CORE) << "Ready to launch" << m_installation.profile.id;
    emit finished(m_installation);
}

void ClientInstaller::mf_download(const QList<GameFile>& arg_files, const std::function<void()>& arg_next)
{
    m_next = arg_next;
    m_downloader.start(arg_files);
}

bool ClientInstaller::mf_addFile(QList<GameFile>& arg_files, const QDir& arg_folder, const ProfileFile& arg_file)
{
    const QString path = ZipArchive::safeJoin(arg_folder.path(), arg_file.path);
    if(path.isEmpty())
    {
        mf_fail(tr("The game's file list contains an unsafe path: %1").arg(arg_file.path));
        return false;
    }
    arg_files.append({arg_file.url, path, arg_file.sha1, arg_file.size});
    return true;
}

bool ClientInstaller::mf_addLibraries(QList<GameFile>& arg_files)
{
    for(const VersionProfile::Library& library : std::as_const(m_installation.profile.libraries))
    {
        if(!mf_addFile(arg_files, GamePaths::libraries(), library.file)) return false;
    }
    return true;
}

void ClientInstaller::mf_onDownloadFailed(const QString& arg_reason)
{
    if(!m_loaderReused)
    {
        mf_fail(arg_reason);
        return;
    }

    //Files the loader's installer built can't be downloaded, only built again
    qCWarning(CORE) << "Installing the mod loader again:" << arg_reason;
    m_loaderReused = false;
    mf_installLoader();
}

void ClientInstaller::mf_fail(const QString& arg_reason)
{
    cancel();
    emit failed(arg_reason);
}

QString ClientInstaller::mf_versionPath() const
{
    return ZipArchive::safeJoin(GamePaths::versions().path(), QString("%1/%1.json").arg(m_request.gameVersion));
}

QString ClientInstaller::mf_loaderProfilePath(const QString& arg_version) const
{
    return ZipArchive::safeJoin(GamePaths::versions().path(),
                                QString("%1/%2-%3.json").arg(m_request.gameVersion,
                                    m_request.flavorInfo.flavorString().toLower(), arg_version));
}
