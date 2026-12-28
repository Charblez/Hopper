//---------------------------------------------------------------------------
// Filename: ModFileDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ModFileDownloader.h"
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QFile>

#include "ModInstallTasks.h"
#include "../core/Logging.h"
#include "../network/HashingFile.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ModFileDownloader::ModFileDownloader(QObject* argp_parent)
    : QObject(argp_parent) {}

ModFileDownloader::~ModFileDownloader()
{
    cancel();
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ModFileDownloader::start(const ModDownloadTask& arg_task, const QString& arg_savePath)
{
    //Downloads land beside the final name and are only moved in once verified
    const QString partialPath = arg_savePath + ".part";
    qCInfo(NETWORK) << "Downloading" << arg_task.fileName << "to" << arg_savePath;

    //Modrinth publishes SHA-512, CurseForge SHA-1
    const bool useSha1 = arg_task.sha512.isEmpty() && !arg_task.sha1.isEmpty();
    const QByteArray expected = (useSha1 ? arg_task.sha1 : arg_task.sha512).toLatin1();

    if(expected.isEmpty()) qCWarning(NETWORK) << "No hash was published to verify" << arg_task.fileName;

    const int generation = ++m_generation;
    const QString fileName = arg_task.fileName;
    HashingFile* p_file = new HashingFile(partialPath, useSha1 ? QCryptographicHash::Sha1 : QCryptographicHash::Sha512);
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(arg_task.url, p_file);
    p_file->setParent(p_ticket);
    mp_ticket = p_ticket;

    //Partial files are cleaned up even if this downloader is gone
    QObject::connect(p_ticket, &NetworkTicket::failed, p_ticket, [partialPath]()
    {
        QFile::remove(partialPath);
    });
    QObject::connect(p_ticket, &NetworkTicket::cancelled, p_ticket, [partialPath]()
    {
        QFile::remove(partialPath);
    });

    QObject::connect(p_ticket, &NetworkTicket::written, this,
                     [this, generation, p_file, partialPath, arg_savePath, expected, fileName]()
    {
        if(generation != m_generation)
        {
            QFile::remove(partialPath);
            return;
        }

        //Hashes are compared case-insensitively since APIs differ
        if(!expected.isEmpty() && p_file->hexDigest().compare(expected, Qt::CaseInsensitive) != 0)
        {
            QFile::remove(partialPath);
            emit failed(tr("%1 failed its integrity check").arg(fileName));
            return;
        }

        QFile::remove(arg_savePath);
        if(!QFile::rename(partialPath, arg_savePath))
        {
            QFile::remove(partialPath);
            emit failed(tr("Couldn't move %1 into place").arg(fileName));
            return;
        }

        emit finished();
    });

    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, generation](const QString& arg_error)
    {
        if(generation == m_generation) emit failed(arg_error);
    });
}

void ModFileDownloader::cancel()
{
    ++m_generation;
    if(mp_ticket) mp_ticket->cancel();
}
