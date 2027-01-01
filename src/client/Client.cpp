//---------------------------------------------------------------------------
// Filename: Client.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "Client.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
Client::Client(QObject* argp_parent) : GameInstance(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool Client::isClient() const { return true; }
bool Client::busy() const { return m_status == PREPARING || m_status == RUNNING; }
QJsonObject Client::extraMetadata() const { return {{"linked_server", m_linkedServer}}; }
void Client::readExtraMetadata(const QJsonObject& arg_json) { setLinkedServer(arg_json.value("linked_server").toString()); }

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Client::eClientStatus Client::status() const { return m_status; }
qreal Client::progress() const { return m_progress; }
QString Client::linkedServer() const { return m_linkedServer; }

void Client::setStatus(eClientStatus arg_status)
{
    if(arg_status == m_status) return;
    m_status = arg_status;
    emit statusChanged();
}

void Client::setProgress(qreal arg_progress)
{
    if(arg_progress == m_progress) return;
    m_progress = arg_progress;
    emit progressChanged();
}

void Client::setLinkedServer(const QString& arg_folderName)
{
    if(arg_folderName == m_linkedServer) return;
    m_linkedServer = arg_folderName;
    emit linkedServerChanged();
}
