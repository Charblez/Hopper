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
// Helpers
//---------------------------------------------------------------------------
namespace
{
    class BoundedHashingFile final : public HashingFile
    {
    public:
        BoundedHashingFile(const QString& arg_path, QCryptographicHash::Algorithm arg_algorithm, qint64 arg_maxBytes)
            : HashingFile(arg_path, arg_algorithm), m_maxBytes(arg_maxBytes) {}

        bool open(OpenMode arg_mode) override
        {
            m_written = 0;
            m_limitExceeded = false;
            return HashingFile::open(arg_mode);
        }

        bool limitExceeded() const { return m_limitExceeded; }

    protected:
        qint64 writeData(const char* arg_data, qint64 arg_length) override
        {
            if(m_maxBytes > 0 && arg_length > m_maxBytes - m_written)
            {
                m_limitExceeded = true;
                setErrorString(QObject::tr("Download exceeds maximum allowed size"));
                return -1;
            }

            const qint64 written = HashingFile::writeData(arg_data, arg_length);
            if(written > 0) m_written += written;
            return written;
        }

    private:
        qint64 m_maxBytes = 0;
        qint64 m_written = 0;
        bool m_limitExceeded = false;
    };
}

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
void ModFileDownloader::setMaxDownloadBytes(qint64 arg_bytes)
{
    m_maxDownloadBytes = arg_bytes > 0 ? arg_bytes : 0;
}

qint64 ModFileDownloader::maxDownloadBytes() const
{
    return m_maxDownloadBytes;
}

void ModFileDownloader::start(const ModDownloadTask& arg_task, const QString& arg_savePath)
{
    //Downloads land beside the final name and are only moved in once verified
    const QString partialPath = arg_savePath + ".part";
    const qint64 limitBytes = m_maxDownloadBytes > 0
                                  ? m_maxDownloadBytes
                                  : (arg_task.isPackArchive ? DEFAULT_MAX_PACK_ARCHIVE_BYTES : DEFAULT_MAX_FILE_BYTES);
    qCInfo(NETWORK) << "Downloading" << arg_task.fileName << "to" << arg_savePath;

    //Modrinth publishes SHA-512, CurseForge SHA-1
    const bool useSha1 = arg_task.sha512.isEmpty() && !arg_task.sha1.isEmpty();
    const QByteArray expected = (useSha1 ? arg_task.sha1 : arg_task.sha512).toLatin1();

    if(expected.isEmpty()) qCWarning(NETWORK) << "No hash was published to verify" << arg_task.fileName;

    const int generation = ++m_generation;
    const QString fileName = arg_task.fileName;
    auto* p_file = new BoundedHashingFile(partialPath,
                                          useSha1 ? QCryptographicHash::Sha1 : QCryptographicHash::Sha512,
                                          limitBytes);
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

    QObject::connect(p_ticket, &NetworkTicket::progress, this,
                     [this, generation, p_ticket, partialPath, limitBytes, fileName](qint64 arg_received, qint64 arg_total)
    {
        if(generation != m_generation) return;
        if(arg_received > limitBytes || (arg_total > 0 && arg_total > limitBytes))
        {
            ++m_generation;
            p_ticket->cancel();
            QFile::remove(partialPath);
            emit failed(tr("%1 exceeds the maximum download size").arg(fileName));
        }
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

    QObject::connect(p_ticket, &NetworkTicket::failed, this,
                     [this, generation, p_file, fileName](const QString& arg_error)
    {
        if(generation != m_generation) return;
        if(p_file->limitExceeded()) emit failed(tr("%1 exceeds the maximum download size").arg(fileName));
        else emit failed(arg_error);
    });
}

void ModFileDownloader::cancel()
{
    ++m_generation;
    if(mp_ticket) mp_ticket->cancel();
}
