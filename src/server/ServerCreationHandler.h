//---------------------------------------------------------------------------
// Filename: ServerCreationHandler.h
// Author: Charles Bassani
// Description: Handles the creation of server instances
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QProcess>
#include <QDir>

#include "../flavor/FlavorInfo.h"
#include "../flavor/FlavorJarDownloader_Base.h"
#include "../version/VersionInfo.h"
#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerCreationHandler : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerCreationHandler(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    Server* create(const QString& arg_serverName,
                   const VersionInfo& arg_version,
                   const FlavorInfo& arg_flavor,
                   const QUrl arg_iconPath = QUrl(),
                   const int arg_javaXms = -1,
                   const int arg_javaXmx = -1,
                   const QStringList& arg_javaArgs = {},
                   const QString& arg_javaBinary = "");
    void signEULA();
    bool pendingEULA();
    void cancel();
    bool isCreating();

private:
    //---------------------------------------------------------------------------
    // Private Functions
    //---------------------------------------------------------------------------
    void mf_ensureServersDir();
    void mf_createServerFolder();
    void mf_copyAndStructureServerIcon();
    void mf_downloadJar();
    void mf_generateFiles();
    void mf_generateMetaDataJson();
    void mf_finishCreation();

    void mf_nextStep();
    void mf_setProgress(const QString& arg_status, int arg_percentage);
    void mf_handleCreationError(const QString& arg_reason);
    void mf_cleanup();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_serverName;
    QString m_cleanedServerName;
    QDir m_serverDir;
    VersionInfo m_versionInfo;
    FlavorInfo m_flavorInfo;
    QUrl m_iconPath;
    int m_javaXms;
    int m_javaXmx;
    QStringList m_javaArgs;
    QString m_javaBinary;

    Server* mp_server = nullptr;
    FlavorJarDownloader_Base* mp_downloader = nullptr;
    QProcess* mp_process = nullptr;
    bool m_creating = false;
    bool m_pendingEULA = false;
    bool m_cancelled = false;
    bool m_goodExit = false;
    int m_step = 0;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onJarDownloaded();
    void ms_onJarDownloadFailed(const QString& arg_reason);
    void ms_onJarDownloadProgress(qint64 arg_received, qint64 arg_total);
    void ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error);
    void ms_onProcessError();
    void ms_onProcessReadyReadStandardOutput();

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void creationProgress(const QString& arg_status, int arg_percentage);
    void pendingEulaSignage();
    void serverCreated();
    void serverCreationFailed(const QString& arg_reason);
};
