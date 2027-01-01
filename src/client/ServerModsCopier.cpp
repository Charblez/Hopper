//---------------------------------------------------------------------------
// Filename: ServerModsCopier.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerModsCopier.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTimer>

#include "../mods/ModSidecar.h"
#include "../mods/ZipArchive.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    //Only Fabric mods name their side in a way that can be relied on
    bool sf_isServerOnly(const QString& arg_path)
    {
        QString error;
        QByteArray json;
        ZipArchive archive(arg_path);
        if(!archive.open(&error) || !archive.fileNames().contains("fabric.mod.json")
           || !archive.readFile("fabric.mod.json", json, &error)) return false;
        return QJsonDocument::fromJson(json).object().value("environment").toString() == "server";
    }
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ServerModsCopier::ServerModsCopier(QObject* argp_parent) : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ServerModsCopier::start(const QDir& arg_serverMods, const QDir& arg_clientMods)
{
    cancel();
    m_source = arg_serverMods;
    m_target = arg_clientMods;
    m_index = 0;
    m_files = m_source.entryList({"*.jar"}, QDir::Files);

    //So the copied mods can still be updated
    if(!m_files.isEmpty() && QFile::exists(ModSidecar::path(m_source.path()))) m_files.append(ModSidecar::FILE_NAME);
    mf_next();
}

void ServerModsCopier::cancel() { ++m_run; }

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerModsCopier::mf_next()
{
    emit progress(m_index, m_files.size());
    if(m_index >= m_files.size())
    {
        emit finished();
        return;
    }

    const QString name = m_files.at(m_index++);
    const QString source = m_source.filePath(name);
    const QString target = m_target.filePath(name);
    if(!sf_isServerOnly(source) && !QFile::exists(target) && (!m_target.mkpath(".") || !QFile::copy(source, target)))
    {
        emit failed(tr("%1 couldn't be copied from the server.").arg(name));
        return;
    }
    QTimer::singleShot(0, this, [this, run = m_run]() { if(run == m_run) mf_next(); });
}
