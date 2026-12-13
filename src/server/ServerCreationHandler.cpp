//---------------------------------------------------------------------------
// Filename: ServerCreationHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerCreationHandler.h"
//---------------------------------------------------------------------------

#include <QProcess>
#include <QTextStream>
#include <QDateTime>
#include <QImage>

#include <algorithm>

#include "../core/Logging.h"
#include "../core/SettingsManager.h"
#include "../flavor/FlavorRegistry.h"
#include "../java/JavaRuntimeManager.h"
#include "../server/JsonServerMetadataHandler.h"
#include "../server/ServerLaunchResolver.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define JAR_PROGRESS_START 10
#define JAR_PROGRESS_END 50

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerCreationHandler::ServerCreationHandler(QObject *argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
Server* ServerCreationHandler::create(const QString& arg_serverName,
                                      const VersionInfo& arg_version,
                                      const FlavorInfo& arg_flavor,
                                      const QUrl arg_iconPath,
                                      const int arg_javaXms,
                                      const int arg_javaXmx,
                                      const QStringList& arg_javaArgs,
                                      const QString& arg_javaBinary)
{
    if(m_creating) return nullptr;

    //Debug announcement
    qCDebug(SERVER) << "Starting server creation for" << arg_serverName;

    //Set internal state
    m_step = 0;
    m_creating = true;
    m_cancelled = false;

    //Set working variables
    AppSettings* p_appSettings = SettingsManager::instance().appSettings();
    DefaultsSettings* p_defaultsSettings = SettingsManager::instance().defaultsSettings();

    m_serverName = arg_serverName.trimmed();
    m_cleanedServerName = QString(m_serverName).replace(' ', '_');
    m_serverDir = QDir(p_appSettings->serversDir()).filePath(m_cleanedServerName);
    m_versionInfo = arg_version;
    m_flavorInfo = arg_flavor;
    m_iconPath = arg_iconPath;
    m_javaXms = (arg_javaXms == -1) ? p_defaultsSettings->javaXms() : arg_javaXms;
    m_javaXmx = (arg_javaXmx == -1) ? p_defaultsSettings->javaXmx() : arg_javaXmx;
    m_javaArgs = (arg_javaArgs.isEmpty()) ? QProcess::splitCommand(p_defaultsSettings->javaArgs()) : arg_javaArgs;
    m_javaBinary = (arg_javaBinary == "") ? p_defaultsSettings->javaBinary() : arg_javaBinary;

    //Without an explicit choice, use an installed Java new enough for the version
    if(m_javaBinary.trimmed().isEmpty())
        m_javaBinary = JavaRuntimeManager::instance().bestRuntimeFor(m_versionInfo.version);

    //Create and setup new server pointer
    mp_server = new Server;

    mp_server->setName(m_serverName);
    mp_server->setCreatedAt(QDateTime::currentDateTime());
    mp_server->setVersionInfo(m_versionInfo);
    mp_server->setFlavorInfo(m_flavorInfo);
    mp_server->setJavaXms(m_javaXms);
    mp_server->setJavaXmx(m_javaXmx);
    mp_server->setJavaArgs(m_javaArgs);
    mp_server->setJavaBinary(m_javaBinary);
    mp_server->setServerDir(m_serverDir);

    //Go to next step
    mf_nextStep();

    return mp_server;
}

void ServerCreationHandler::signEULA()
{
    if(m_cancelled || !m_pendingEULA) return;

    //Debug announcement
    qCDebug(SERVER) << "Signing EULA for" << m_serverName;

    //Create and sign the eula file
    QFile eulaFile(m_serverDir.filePath("eula.txt"));
    if(!eulaFile.open(QIODevice::WriteOnly))
    {
        mf_handleCreationError("Couldn't open EULA file for writing");
        return;
    }

    if(eulaFile.write("eula=true") == -1)
    {
        eulaFile.close();
        mf_handleCreationError("Couldn't write EULA file");
        return;
    }

    eulaFile.close();
    m_pendingEULA = false;

    //Turn server state back to generating
    mp_server->setStatus(Server::GENERATING);

    //Go to next step
    mf_nextStep();
}

bool ServerCreationHandler::pendingEULA()
{
    return m_pendingEULA;
}

void ServerCreationHandler::cancel()
{
    if(m_cancelled || !m_creating) return;

    //Queued steps check this flag, so nothing runs after cleanup
    m_cancelled = true;
    mf_cleanup();
    emit serverCreationFailed("Creation cancelled: " + m_serverName);
}

bool ServerCreationHandler::isCreating()
{
    return m_creating;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerCreationHandler::mf_ensureServersDir()
{
    QDir baseDir = SettingsManager::instance().appSettings()->serversDir();

    if(!baseDir.exists())
    {
        baseDir.mkpath(".");
        qCWarning(CORE) << "Servers dir missing. Recreated";
    }
}

void ServerCreationHandler::mf_createServerFolder()
{
    //Debug announcement
    qCDebug(SERVER) << "Creating server folder for" << m_serverName;

    //Ensure servers dir exists
    mf_ensureServersDir();

    //Check servers dir to see if server exists. Not an error to clean up:
    //the existing folder belongs to another server.
    QStringList servers = QDir(SettingsManager::instance().appSettings()->serversDir()).entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
    if(servers.contains(m_cleanedServerName, Qt::CaseInsensitive))
    {
        m_creating = false;
        mp_server->setStatus(Server::BROKEN);
        emit serverCreationFailed("Server already exists: " + m_serverName);
        return;
    }

    //Create server dir
    if(!m_serverDir.mkpath("."))
    {
        m_creating = false;
        mp_server->setStatus(Server::BROKEN);
        emit serverCreationFailed("Couldn't create server folder: " + m_serverName);
        return;
    }

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::mf_copyAndStructureServerIcon()
{
    if(!m_iconPath.isEmpty() && m_iconPath != QUrl(""))
    {
        //Debug announcement
        qCDebug(SERVER) << "Generating images for" << m_serverName;

        //Convert QML file URLS to local OS path
        QString sourcePath = m_iconPath.isLocalFile() ? m_iconPath.toLocalFile() : m_iconPath.toString();
        QString highResIconPath = m_serverDir.filePath("icon.png");
        QString serverIconPath = m_serverDir.filePath("server-icon.png");

        QImage originalImage(sourcePath);
        if(!originalImage.isNull())
        {
            int size = std::min(originalImage.width(), originalImage.height());
            int x = (originalImage.width() - size) / 2;
            int y = (originalImage.height() - size) / 2;

            QImage squareImage = originalImage.copy(x, y, size, size);
            QImage squareDownscale = squareImage.scaled(64, 64, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

            bool savedSquare = squareImage.save(highResIconPath);
            bool savedDownscale = squareDownscale.save(serverIconPath);

            if(!(savedSquare && savedDownscale))
            {
                qCWarning(SERVER) << "Couldn't save icons for" << m_serverName << ": continuing";
            }

            mp_server->setHasIcon(true);
        }
        else
        {
            qCWarning(SERVER) << "Icon path null for" << m_serverName << ": continuing";
        }
    }
    else
    {
        qCDebug(SERVER) << "No icon path provided for" << m_serverName << ": continuing";
    }

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::mf_downloadJar()
{
    //Debug announcement
    qCDebug(SERVER) << "Downloading server jar for" << m_serverName;

    //Get the correct downloader for the flavor
    mp_downloader = FlavorRegistry::createJarDownloader(m_flavorInfo.flavor, this);
    if(!mp_downloader)
    {
        mf_handleCreationError("Flavor doesn't exist");
        return;
    }

    //Connect downloader signals
    QObject::connect(mp_downloader, &FlavorJarDownloader_Base::jarDownloaded,
                     this, &ServerCreationHandler::ms_onJarDownloaded,
                     Qt::SingleShotConnection);
    QObject::connect(mp_downloader, &FlavorJarDownloader_Base::jarDownloadFailed,
                     this, &ServerCreationHandler::ms_onJarDownloadFailed,
                     Qt::SingleShotConnection);
    QObject::connect(mp_downloader, &FlavorJarDownloader_Base::progress,
                     this, &ServerCreationHandler::ms_onJarDownloadProgress);
    QObject::connect(mp_downloader, &FlavorJarDownloader_Base::statusChanged,
                     mp_server, &Server::setStatusMessage);

    //Start the download
    mp_downloader->download({m_versionInfo.version, m_serverDir, m_flavorInfo, m_javaBinary});
}

void ServerCreationHandler::mf_generateFiles()
{
    //Debug announcement
    qCDebug(SERVER) << "Generating files for" << m_serverName;

    const ServerLaunchCommand command = ServerLaunchResolver::resolve(*mp_server);
    if(!command.isValid())
    {
        mf_handleCreationError(command.error);
        return;
    }

    //Create and setup the qprocess
    mp_process = new QProcess(this);
    mp_process->setWorkingDirectory(m_serverDir.absolutePath());
    mp_process->setProgram(command.program);
    mp_process->setArguments(command.arguments);

    //Connect process signals
    QObject::connect(mp_process, &QProcess::finished,
                     this, &ServerCreationHandler::ms_onProcessFinished,
                     Qt::SingleShotConnection);

    QObject::connect(mp_process, &QProcess::errorOccurred,
                     this, &ServerCreationHandler::ms_onProcessError,
                     Qt::SingleShotConnection);

    QObject::connect(mp_process, &QProcess::readyReadStandardOutput,
                     this, &ServerCreationHandler::ms_onProcessReadyReadStandardOutput);

    //Start process to generate files
    mp_process->start();
}

void ServerCreationHandler::mf_generateMetaDataJson()
{
    //Debug announcement
    qCDebug(SERVER) << "Generating metadata file for" << m_serverName;

    //Store information to the metadata doc
    if(!JsonServerMetadataHandler::saveMetadata(*mp_server))
    {
        mf_handleCreationError("Failed to save metadata");
        return;
    }

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::mf_finishCreation()
{
    //Debug announcement
    qCDebug(SERVER) << "Created server" << m_serverName;

    //Set status to down
    mp_server->setStatusMessage("");
    mp_server->setStatus(Server::STOPPED);

    //Clear flags
    m_creating = false;
    m_goodExit = false;

    //Success
    emit creationProgress("Done", 100);
    emit serverCreated();
}

void ServerCreationHandler::mf_nextStep()
{
    QMetaObject::invokeMethod(this, [this](){
        if(m_cancelled || !m_creating) return;

        switch(m_step++)
        {
            case 0:
                mp_server->setStatus(Server::GENERATING);
                mf_setProgress("Creating server folder", 0);
                mf_createServerFolder();
                break;
            case 1:
                mf_setProgress("Generating server icons", 5);
                mf_copyAndStructureServerIcon();
                break;
            case 2:
                mf_setProgress("Downloading server jar", JAR_PROGRESS_START);
                mf_downloadJar();
                break;
            case 3:
                mf_setProgress("Waiting for EULA", JAR_PROGRESS_END);
                m_pendingEULA = true;
                emit pendingEulaSignage();
                break;
            case 4:
                mf_setProgress("Generating server files", 60);
                mf_generateFiles();
                break;
            case 5:
                mf_setProgress("Saving server details", 90);
                mf_generateMetaDataJson();
                break;
            case 6:
                mf_finishCreation();
                break;
            default:
                m_step = 0;
                break;
        }
    }, Qt::QueuedConnection);
}

void ServerCreationHandler::mf_setProgress(const QString& arg_status, int arg_percentage)
{
    mp_server->setStatusMessage(arg_status);
    emit creationProgress(arg_status, arg_percentage);
}

void ServerCreationHandler::mf_handleCreationError(const QString& arg_reason)
{
    if(m_cancelled) return;

    //Clean up everything and fail
    qCWarning(SERVER) << "Server creation failed for" << m_serverName << ":" << arg_reason;
    mf_cleanup();
    emit serverCreationFailed(arg_reason + ": " + m_serverName);
}

void ServerCreationHandler::mf_cleanup()
{
    //Debug announcement
    qCDebug(SERVER) << "Cleaning up server files for" << m_serverName;

    //Set status to broken
    mp_server->setStatusMessage("");
    mp_server->setStatus(Server::BROKEN);

    //Stop downloader
    if(mp_downloader)
    {
        mp_downloader->disconnect(this);
        mp_downloader->cancel();
        mp_downloader->deleteLater();
        mp_downloader = nullptr;
    }

    //Stop process
    if(mp_process)
    {
        mp_process->disconnect(this);
        if(mp_process->state() != QProcess::NotRunning)
        {
            mp_process->kill();
            mp_process->waitForFinished(500);
        }
        mp_process->deleteLater();
        mp_process = nullptr;
    }

    //Clear folder
    if(m_serverDir.exists())
    {
        if(!m_serverDir.removeRecursively())
        {
            qCWarning(SERVER) << "Failed to cleanup server folder for" << m_serverName;
        }
    }

    //Set flags
    m_creating = false;
    m_pendingEULA = false;
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerCreationHandler::ms_onJarDownloaded()
{
    //Record the build/loader that was actually installed
    mp_server->setFlavorInfo(mp_downloader->resolvedFlavorInfo());
    mp_downloader->deleteLater();
    mp_downloader = nullptr;
    mp_server->setStatus(Server::PENDING_EULA);
    mf_nextStep();
}

void ServerCreationHandler::ms_onJarDownloadFailed(const QString& arg_reason)
{
    mp_downloader->deleteLater();
    mp_downloader = nullptr;
    mf_handleCreationError("Failed to install server: " + arg_reason);
}

void ServerCreationHandler::ms_onJarDownloadProgress(qint64 arg_received, qint64 arg_total)
{
    if(arg_total <= 0) return;
    const int span = JAR_PROGRESS_END - JAR_PROGRESS_START;
    emit creationProgress(mp_server->statusMessage(),
                          JAR_PROGRESS_START + int(span * arg_received / arg_total));
}

void ServerCreationHandler::ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error)
{
    mp_process->deleteLater();
    mp_process = nullptr;
    if(arg_error != QProcess::NormalExit)
    {
        mf_handleCreationError("Server process exited unexpectedly");
    }
    else if(m_goodExit)
    {
        //Go to next step
        mf_nextStep();
    }
    else
    {
        mf_handleCreationError(QString("Server stopped before finishing setup (exit code %1)").arg(arg_returnCode));
    }
}

void ServerCreationHandler::ms_onProcessError()
{
    //Crashes are reported through finished; only launch failures end here
    if(!mp_process || mp_process->state() != QProcess::NotRunning
       || mp_process->error() != QProcess::FailedToStart) return;

    const QString reason = "Couldn't start Java: " + mp_process->errorString();
    mp_process->deleteLater();
    mp_process = nullptr;
    mf_handleCreationError(reason);
}

void ServerCreationHandler::ms_onProcessReadyReadStandardOutput()
{
    QTextStream stream(mp_process->readAllStandardOutput());

    while(!stream.atEnd())
    {
        QString line = stream.readLine().trimmed();
        if(line.contains("Done (") && line.contains(")! For help, type"))
        {
            //Close the process
            m_goodExit = true;
            mp_process->write("stop\n");
        }
    }
}
