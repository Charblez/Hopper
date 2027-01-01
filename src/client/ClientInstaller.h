//---------------------------------------------------------------------------
// Filename: ClientInstaller.h
// Author: Charles Bassani
// Description: Gets everything one launch needs: profile, jar, libraries,
//              assets, loader and Java, downloading only what is missing
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <functional>

#include "GameFileDownloader.h"
#include "JavaRuntimeInstaller.h"
#include "VersionProfile.h"
#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class AssetIndex;
class LoaderInstaller_Base;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ClientInstallRequest
{
    QString gameVersion;
    FlavorInfo flavorInfo;      //loader empty means the latest
    QString javaPath;           //Empty means the runtime Mojang names for the version
};

struct ClientInstallation
{
    VersionProfile profile;     //Loader already merged in
    FlavorInfo flavorInfo;      //With the loader that was installed
    QString clientJarPath;
    QString javaPath;
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientInstaller : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ClientInstaller(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Ends with finished or failed, unless cancelled. Works without a
    //connection when nothing is missing.
    void start(const ClientInstallRequest& arg_request);
    void cancel();

    //Tests only: empty URLs restore the defaults
    static void setSources(const QString& arg_manifestUrl, const QString& arg_assetsUrl);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Steps in order, each starting the next one when it is done
    void mf_findVersion();
    void mf_downloadVersion();
    void mf_readVersion();
    void mf_installGame();
    void mf_installAssets();
    void mf_installJava();
    void mf_useJava(const QString& arg_javaPath);
    void mf_installLoader();
    void mf_mergeLoader(const QJsonObject& arg_json, const QString& arg_version);
    void mf_finish();

    void mf_copyAssets(const AssetIndex& arg_index);
    void mf_download(const QList<GameFile>& arg_files, const std::function<void()>& arg_next);
    bool mf_addFile(QList<GameFile>& arg_files, const QDir& arg_folder, const ProfileFile& arg_file);
    bool mf_addLibraries(QList<GameFile>& arg_files);
    void mf_onDownloadFailed(const QString& arg_reason);
    void mf_fail(const QString& arg_reason);
    QString mf_versionPath() const;

    //Kept beside the version, so launching doesn't need the loader's servers
    QString mf_loaderProfilePath(const QString& arg_version) const;

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    ClientInstallRequest m_request;
    ClientInstallation m_installation;
    GameFileDownloader m_downloader;
    JavaRuntimeInstaller m_javaInstaller;
    QPointer<LoaderInstaller_Base> mp_loaderInstaller;
    std::function<void()> m_next;       //After the current download
    bool m_loaderReused = false;        //Profile came from an earlier install
    int m_run = 0;                      //Tells a cancelled run's answers apart

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void statusChanged(const QString& arg_status);
    void progress(qint64 arg_done, qint64 arg_total);
    void finished(const ClientInstallation& arg_installation);
    void failed(const QString& arg_reason);
};
