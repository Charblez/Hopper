//---------------------------------------------------------------------------
// Filename: ServerCreationHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerCreationHandler.h"
//---------------------------------------------------------------------------

#include <QProcess>
#include <QTextStream>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QDateTime>
#include <QImage>

#include <algorithm>

#include "../core/Logging.h"
#include "../core/AppConfigManager.h"
#include "../vanilla/VanillaJarDownloader.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerCreationHandler::ServerCreationHandler(QObject *argp_parent)
    : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
Server* ServerCreationHandler::create(const QString& arg_serverName,
                                      FlavorInfo::eFlavors arg_flavor,
                                      const QString& arg_version,
                                      const QString& arg_secondary,
                                      const QUrl arg_iconPath,
                                      const int arg_javaXms,
                                      const int arg_javaXmx,
                                      const QStringList& arg_javaArgs,
                                      const QString& arg_javaBinary)
{
    if(m_creating) return nullptr;

    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Starting server creation for" << arg_serverName;

    //Set internal state
    m_step = 0;
    m_creating = true;
    m_serverName = arg_serverName.trimmed();
    m_cleanedServerName = m_serverName.replace(' ', '_');
    m_serverPath = QDir(AppConfigManager::instance().serversPath()).filePath(m_cleanedServerName);
    m_version = arg_version;
    m_flavor = arg_flavor;
    m_iconPath = arg_iconPath;

    //Create server pointer
    mp_server = new Server;

    mp_server->setName(arg_serverName.trimmed());
    mp_server->setCreationDateTime(QDateTime::currentDateTime());
    mp_server->setSecondary(arg_secondary);
    mp_server->setServerDir(m_serverPath);
    mp_server->setJavaXms((arg_javaXms == -1) ? AppConfigManager::instance().defaultJavaXms() : arg_javaXms);
    mp_server->setJavaXmx((arg_javaXmx == -1) ? AppConfigManager::instance().defaultJavaXmx() : arg_javaXmx);
    mp_server->setJavaArgs((arg_javaArgs.isEmpty()) ? AppConfigManager::instance().defaultJavaArgs() : arg_javaArgs);
    mp_server->setJavaBinary((arg_javaBinary == "") ? AppConfigManager::instance().defaultJavaBinary() : arg_javaBinary);

    //Go to next step
    mf_nextStep();

    return mp_server;
}

void ServerCreationHandler::signEula()
{
    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Signing EULA for" << m_serverName;

    //Create and sign the eula file
    QFile eulaFile(m_serverPath.filePath("eula.txt"));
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

    //Turn server state back to generating
    mp_server->setStatus(Server::GENERATING);

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::cancel()
{
    m_cancelled = true;
    mf_handleCancellation();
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
    QDir baseDir(AppConfigManager::instance().serversPath());

    if(!baseDir.exists())
    {
        baseDir.mkpath(".");
        qCWarning(CORE) << "Servers dir missing. Recreated";
    }
}

void ServerCreationHandler::mf_createServerFolder()
{
    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Creating server folder for" << m_serverName;

    //Ensure servers dir exists
    mf_ensureServersDir();

    //Check servers dir to see if server exists
    QDir serversDir = AppConfigManager::instance().serversPath();
    QStringList servers = serversDir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name | QDir::IgnoreCase);
    if(servers.contains(m_cleanedServerName, Qt::CaseInsensitive))
    {
        emit serverCreationFailed("Server already exists: " + m_serverName);
        mp_server->setStatus(Server::BROKEN);
        return;
    }

    //Create server dir
    if(!QDir(m_serverPath).mkpath("."))
    {
        emit serverCreationFailed("Couldn't create server folder: " + m_serverName);
        mp_server->setStatus(Server::BROKEN);
        return;
    }

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::mf_copyAndStructureServerIcon()
{
    if(!m_iconPath.isEmpty())
    {
        //Check for cancel
        mf_handleCancellation();

        //Debug announcement
        qCDebug(SERVER) << "Generating images for" << m_serverName;

        //Convert QML file URLS to local OS path
        QString sourcePath = m_iconPath.isLocalFile() ? m_iconPath.toLocalFile() : m_iconPath.toString();
        QString highResIconPath = m_serverPath.filePath("icon.png");
        QString serverIconPath = m_serverPath.filePath("server-icon.png");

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
    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Downloading server jar for" << m_serverName;

    //Get the correct downloader for the flavor
    switch(m_flavor)
    {
        case FlavorInfo::VANILLA:
            mp_downloader = new VanillaJarDownloader;
            break;
        case FlavorInfo::PAPER:
        case FlavorInfo::SPIGOT:
        case FlavorInfo::PURPUR:
        case FlavorInfo::FABRIC:
        case FlavorInfo::FORGE:
        case FlavorInfo::NEOFORGE:
        default:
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

    //Start the download
    mp_downloader->download(m_version, m_serverPath.filePath("server.jar"), mp_server->secondary());
}

void ServerCreationHandler::mf_generateFiles()
{
    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Generating files for" << m_serverName;

    //Create and setup the qprocess
    mp_process = new QProcess(this);
    mp_process->setWorkingDirectory(m_serverPath.absolutePath());
    mp_process->setProgram("java");
    mp_process->setArguments({"-jar", "server.jar", "nogui"});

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
    //Check for cancel
    mf_handleCancellation();

    //Debug announcement
    qCDebug(SERVER) << "Generating metadata file for" << m_serverName;

    //Store information to the metadata doc
    QJsonObject metadataObj;
    QJsonDocument metadataDoc;

    metadataObj.insert("server_name", m_serverName);
    metadataObj.insert("version", m_version);
    metadataObj.insert("secondary", mp_server->secondary());
    metadataObj.insert("flavor", m_flavor);
    metadataObj.insert("created_at", mp_server->creationDateTime().toString(Qt::ISODate));
    metadataObj.insert("java_binary", mp_server->javaBinary());
    metadataObj.insert("java_args", QJsonArray::fromStringList(mp_server->javaArgs()));
    metadataObj.insert("java_xms", mp_server->javaXms());
    metadataObj.insert("java_xmx", mp_server->javaXmx());
    metadataDoc.setObject(metadataObj);

    QFile metadataFile(m_serverPath.filePath("metadata.json"));

    if(!metadataFile.open(QIODevice::WriteOnly))
    {
        mf_handleCreationError("Couldn't open metadata file for writing");
        return;
    }

    if(metadataFile.write(metadataDoc.toJson()) == -1)
    {
        metadataFile.close();
        mf_handleCreationError("Couldn't write metadata file");
        return;
    }

    metadataFile.close();

    //Go to next step
    mf_nextStep();
}

void ServerCreationHandler::mf_finishCreation()
{
    //Debug announcement
    qCDebug(SERVER) << "Created server" << m_serverName;

    //Set status to down
    mp_server->setStatus(Server::DOWN);

    //Clear flags
    m_cancelled = false;
    m_creating = false;
    m_goodExit = false;

    //Success
    emit creationProgress("Done", 100);
    emit serverCreated();
}

void ServerCreationHandler::mf_nextStep()
{
    QMetaObject::invokeMethod(this, [this]() {
        switch(m_step++)
        {
            case 0:
                mp_server->setStatus(Server::GENERATING);
                emit creationProgress("Creating server folder", 0);
                mf_createServerFolder();
                break;
            case 1:
                emit creationProgress("Generating server icons", 10);
                mf_copyAndStructureServerIcon();
                break;
            case 2:
                emit creationProgress("Downloading server jar", 20);
                mf_downloadJar();
                break;
            case 3:
                emit creationProgress("Pending EULA signage", 50);
                emit pendingEulaSignage();
                break;
            case 4:
                emit creationProgress("Generating server files", 40);
                mf_generateFiles();
                break;
            case 5:
                emit creationProgress("Generating metadata", 90);
                mf_generateMetaDataJson();
                break;
            case 6:
                emit creationProgress("Server created", 100);
                mf_finishCreation();
                break;
            default:
                m_step = 0;
                break;
        }
    }, Qt::QueuedConnection);
}

void ServerCreationHandler::mf_handleCancellation()
{
    //Check if cancelled
    if(!m_cancelled) return;

    //Clean up everything and fail
    mf_cleanup();
    emit serverCreationFailed("Creation cancelled: " + m_serverName);
}

void ServerCreationHandler::mf_handleCreationError(const QString& arg_reason)
{
    //Clean up everything and fail
    mf_cleanup();
    emit serverCreationFailed(arg_reason + ": " + m_serverName);
}

void ServerCreationHandler::mf_cleanup()
{
    //Debug announcement
    qCDebug(SERVER) << "Cleaning up server files for" << m_serverName;

    //Set status to broken
    mp_server->setStatus(Server::BROKEN);

    //Stop downloader
    if(mp_downloader)
    {
        mp_downloader->disconnect();
        mp_downloader->cancel();
        mp_downloader->deleteLater();
        mp_downloader = nullptr;
    }

    //Stop process
    if(mp_process)
    {
        mp_process->disconnect();
        if(mp_process->state() != QProcess::NotRunning)
        {
            mp_process->kill();
            mp_process->waitForFinished(500);
        }
        mp_process->deleteLater();
        mp_process = nullptr;
    }

    //Clear folder
    if(m_serverPath.exists())
    {
        if(!m_serverPath.removeRecursively())
        {
            qCWarning(SERVER) << "Failed to cleanup server folder for" << m_serverName;
        }
    }

    //Set flags
    m_creating = false;
    m_cancelled = false;
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerCreationHandler::ms_onJarDownloaded()
{
    mp_downloader->deleteLater();
    mp_downloader = nullptr;
    mp_server->setStatus(Server::PENDING_ACTION);
    mf_nextStep();
}

void ServerCreationHandler::ms_onJarDownloadFailed()
{
    mp_downloader->deleteLater();
    mp_downloader = nullptr;
    mf_handleCreationError("Failed to download server jar");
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
        //Clear the world folder if user wants to change seed
        QDir worldPath = m_serverPath.filePath("world");
        if(worldPath.exists())
        {
            if(!worldPath.removeRecursively())
            {
                qCWarning(SERVER) << "Failed to cleanup world folder for" << m_serverName;
            }
        }

        //Go to next step
        mf_nextStep();
    }
}

void ServerCreationHandler::ms_onProcessError()
{
    mp_process->deleteLater();
    mp_process = nullptr;
    mf_handleCreationError("Failed to generate server files");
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

