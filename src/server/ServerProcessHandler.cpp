//---------------------------------------------------------------------------
// Filename: ServerProcessHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerProcessHandler.h"
//---------------------------------------------------------------------------

#include "src/core/Logging.h"
#include "ServerProcessHandler.h"

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerProcessHandler::ServerProcessHandler(Server &arg_server)
    : m_server(arg_server), QObject(&arg_server)
{
    QObject::connect(&m_server, &QObject::destroyed, [this](){
        delete this;
    });
}

ServerProcessHandler::~ServerProcessHandler()
{
    if(this->parent() != nullptr)
    {
        stop();
    }
    else
    {
        if(m_process.isOpen()) m_process.kill();
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerProcessHandler::start()
{
    if(m_server.status() == Server::STOPPED)
    {
        //Announcement + handling
        qCDebug(SERVER) << "Server starting:" << m_server.name();
        m_server.setStatus(Server::STARTING);
        emit serverStarting();

        //Generate java  arguments
        QStringList args = {"-jar", "server.jar", "nogui"};
        args += m_server.javaArgs();

        //Set process options
        m_process.setWorkingDirectory(m_server.serverDir().absolutePath());
        m_process.setArguments(args);
        m_process.setProgram(m_server.javaBinary() == "" ? "java" : m_server.javaBinary());

        //Connect process signals
        QObject::connect(&m_process, &QProcess::finished,
                         this, &ServerProcessHandler::ms_onProcessFinished,
                         Qt::SingleShotConnection);

        QObject::connect(&m_process, &QProcess::errorOccurred,
                         this, &ServerProcessHandler::ms_onProcessError,
                         Qt::SingleShotConnection);

        QObject::connect(&m_process, &QProcess::readyReadStandardOutput,
                         this, &ServerProcessHandler::ms_onProcessReadyReadStandardOutput);

        QObject::connect(&m_process, &QProcess::readyReadStandardError,
                         this, &ServerProcessHandler::ms_onProcessReadyReadStandardError);

        //start the process
        m_process.open();
    }
}

bool ServerProcessHandler::writeLine(const QString &arg_line)
{
    if(m_server.status() == Server::RUNNING)
    {
        //If empty do nothing
        if(arg_line.length() == 0) return true;

        return m_process.write(arg_line.toUtf8() + '\n') != -1;
    }

    return false;
}

void ServerProcessHandler::stop()
{
    if(m_server.status() == Server::RUNNING)
    {
        //Announcement + handling
        qCDebug(SERVER) << "Server stopping:" << m_server.name();
        m_server.setStatus(Server::STOPPING);
        emit serverStopping();

        m_process.write("stop\n");
        if(!m_process.waitForFinished()) m_process.kill();
    }
}

//---------------------------------------------------------------------------
// Private Slots
//---------------------------------------------------------------------------
void ServerProcessHandler::ms_onProcessFinished(int arg_returnCode, QProcess::ExitStatus arg_error)
{
    if(arg_error != QProcess::NormalExit)
    {
        ms_onProcessError();
    }
    else
    {
        //Announcement + handling
        qCDebug(SERVER) << "Server stopped:" << m_server.name();
        m_server.setStatus(Server::STOPPED);
        emit serverStopped();
    }
}

void ServerProcessHandler::ms_onProcessError()
{
    //Announcement + handling
    qCCritical(SERVER) << "Server crashed:" << m_server.name();
    m_server.setStatus(Server::CRASHED);
    emit serverCrashed();
}

void ServerProcessHandler::ms_onProcessReadyReadStandardOutput()
{
    QByteArray data = m_process.readAllStandardOutput();
    if(m_server.status() != Server::RUNNING)
    {
        QTextStream stream(data);

        while(!stream.atEnd())
        {
            QString line = stream.readLine().trimmed();
            if(line.contains("Done (") && line.contains(")! For help, type"))
            {
                //Announcement + handling
                qCDebug(SERVER) << "Server started:" << m_server.name();
                m_server.setStatus(Server::RUNNING);
                emit serverStarted();
            }
        }
    }

    emit stdOutReady(data);
}

void ServerProcessHandler::ms_onProcessReadyReadStandardError()
{
    emit stdErrReady(m_process.readAllStandardError());
}