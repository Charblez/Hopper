//---------------------------------------------------------------------------
// Filename: GameFileDownloader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "GameFileDownloader.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QFileInfo>
#include <QSet>
#include <QThread>
#include <atomic>
#include <filesystem>
#include <vector>

#include "../core/Logging.h"
#include "../network/HashingFile.h"
#include "../network/NetworkAccessManager.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define PARALLEL_DOWNLOADS 16
#define MAX_RETRIES 3
#define PROGRESS_INTERVAL_MS 50

//---------------------------------------------------------------------------
// Types
//---------------------------------------------------------------------------
//Shared with the threads looking at the files, which may outlive the downloader
struct GameFileDownloader::Check
{
    QList<GameFile> files;
    std::vector<char> missing;  //One per file, so threads never share an entry
    std::atomic<qsizetype> next = 0;
    std::atomic<bool> cancelled = false;
    int running = 0;            //Only used by the downloader's own thread

    void run();
};

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    bool sf_isRight(const GameFile& arg_file)
    {
        const QFileInfo info(arg_file.path);
        if(!info.isFile() || (arg_file.size >= 0 && info.size() != arg_file.size)) return false;
        if(arg_file.sha1.isEmpty()) return true;

        QFile file(arg_file.path);
        QCryptographicHash hash(QCryptographicHash::Sha1);
        return file.open(QIODevice::ReadOnly) && hash.addData(&file) && hash.result().toHex() == arg_file.sha1.toLower();
    }

    //Two clients can download the same file at once, so each gets its own
    QString sf_partialPath(const QString& arg_path)
    {
        static int count = 0;
        return QString("%1.%2.part").arg(arg_path).arg(++count);
    }
}

void GameFileDownloader::Check::run()
{
    for(qsizetype i = next++; i < files.size() && !cancelled; i = next++) missing[size_t(i)] = !sf_isRight(files[i]);
}

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
GameFileDownloader::GameFileDownloader(QObject* argp_parent) : QObject(argp_parent) {}

GameFileDownloader::~GameFileDownloader()
{
    cancel();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void GameFileDownloader::start(const QList<GameFile>& arg_files)
{
    cancel();

    const auto p_check = std::make_shared<Check>();
    QSet<QString> seen;
    for(const GameFile& file : arg_files)
    {
        if(seen.contains(file.path)) continue;
        seen.insert(file.path);
        p_check->files.append(file);
    }
    p_check->missing.resize(size_t(p_check->files.size()));
    p_check->running = qBound(1, int(p_check->files.size()), qMax(1, QThread::idealThreadCount()));
    mp_check = p_check;

    for(int i = p_check->running; i > 0; --i)
    {
        QThread* p_thread = QThread::create([p_check]() { p_check->run(); });
        QObject::connect(p_thread, &QThread::finished, p_thread, &QObject::deleteLater);
        QObject::connect(p_thread, &QThread::finished, this, [this, p_check]()
        {
            if(--p_check->running == 0 && p_check == mp_check) mf_onChecked();
        });
        p_thread->setObjectName("Game file check");
        p_thread->start();
    }
}

void GameFileDownloader::cancel()
{
    if(mp_check) mp_check->cancelled = true;
    mp_check.reset();
    m_queue.clear();

    //Cancelling a ticket answers right away, so forget them all first
    const QList<NetworkTicket*> tickets = m_transfers.keys();
    m_transfers.clear();
    for(NetworkTicket* p_ticket : tickets)
    {
        p_ticket->disconnect(this);
        p_ticket->cancel();
    }
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void GameFileDownloader::mf_onChecked()
{
    const std::shared_ptr<Check> p_check = std::move(mp_check);
    m_done = 0;
    m_total = 0;
    for(qsizetype i = 0; i < p_check->files.size(); ++i)
    {
        if(!p_check->missing[size_t(i)]) continue;
        const GameFile& file = p_check->files[i];
        const QFileInfo info(file.path);
        if(file.url.isEmpty())
        {
            mf_fail(tr("The mod loader's installer didn't create %1. Try another loader version.").arg(info.fileName()));
            return;
        }
        if(!QDir().mkpath(info.absolutePath()))
        {
            mf_fail(tr("Couldn't create the folder %1. Check that Hopper may write there.")
                        .arg(QDir::toNativeSeparators(info.absolutePath())));
            return;
        }
        m_queue.append({file});
        m_total += qMax<qint64>(0, file.size);
    }

    if(!m_queue.isEmpty()) qCInfo(NETWORK) << "Downloading" << m_queue.size() << "game files," << m_total << "bytes";
    mf_fill();
}

void GameFileDownloader::mf_fill()
{
    while(!m_queue.isEmpty() && m_transfers.size() < PARALLEL_DOWNLOADS) mf_fetch(m_queue.takeFirst());
    if(!m_transfers.isEmpty()) return;

    if(m_total > 0) emit progress(m_total, m_total);
    emit finished();
}

void GameFileDownloader::mf_fetch(Transfer arg_transfer)
{
    const QString partialPath = sf_partialPath(arg_transfer.file.path);
    HashingFile* p_file = new HashingFile(partialPath, QCryptographicHash::Sha1);

    //Anything the user is waiting for elsewhere goes before thousands of assets
    NetworkTicket* p_ticket = NetworkAccessManager::instance().fetchData(arg_transfer.file.url, p_file,
                                                                         NetworkTicket::LOW);
    p_ticket->setMaxRetries(MAX_RETRIES);
    p_file->setParent(p_ticket);
    m_transfers.insert(p_ticket, arg_transfer);

    //The partial file goes away even if this downloader is gone; once it was
    //moved into place there is nothing left to remove
    QObject::connect(p_ticket, &QObject::destroyed, [partialPath]() { QFile::remove(partialPath); });

    QObject::connect(p_ticket, &NetworkTicket::progress, this, [this, p_ticket](qint64 arg_received, qint64 arg_total)
    {
        mf_onProgress(p_ticket, arg_received, arg_total);
    });
    QObject::connect(p_ticket, &NetworkTicket::written, this, [this, p_ticket, p_file, partialPath]()
    {
        mf_onWritten(m_transfers.take(p_ticket), partialPath, p_file->hexDigest());
    });
    QObject::connect(p_ticket, &NetworkTicket::failed, this, [this, p_ticket](const QString& arg_error)
    {
        const QString name = QFileInfo(m_transfers.take(p_ticket).file.path).fileName();
        mf_fail(tr("Couldn't download %1: %2. Check your internet connection and try again.").arg(name, arg_error));
    });

    //Not from cancel(), which disconnects first: a server that stops sending
    //is reported this way
    QObject::connect(p_ticket, &NetworkTicket::cancelled, this, [this, p_ticket]()
    {
        Transfer transfer = m_transfers.take(p_ticket);
        m_done -= transfer.received;
        transfer.received = 0;
        if(++transfer.attempt > MAX_RETRIES)
        {
            mf_fail(tr("Couldn't download %1: the server stopped answering. Check your internet connection and "
                       "try again.").arg(QFileInfo(transfer.file.path).fileName()));
            return;
        }
        m_queue.append(transfer);
        mf_fill();
    });
}

void GameFileDownloader::mf_onProgress(NetworkTicket* argp_ticket, qint64 arg_received, qint64 arg_total)
{
    const auto it = m_transfers.find(argp_ticket);
    if(it == m_transfers.end()) return;

    if(it->file.size < 0 && arg_total > 0)
    {
        it->file.size = arg_total;
        m_total += arg_total;
    }

    //Before its size is known a file counts for nothing
    const qint64 received = qMin(arg_received, qMax<qint64>(0, it->file.size));
    m_done += received - it->received;
    it->received = received;

    if(m_sinceProgress.isValid() && m_sinceProgress.elapsed() < PROGRESS_INTERVAL_MS) return;
    m_sinceProgress.start();
    if(m_total > 0) emit progress(m_done, m_total);
}

void GameFileDownloader::mf_onWritten(const Transfer& arg_transfer, const QString& arg_partialPath,
                                      const QByteArray& arg_sha1)
{
    const GameFile& file = arg_transfer.file;
    const QString name = QFileInfo(file.path).fileName();
    const qint64 size = QFileInfo(arg_partialPath).size();

    if((file.size >= 0 && size != file.size) || (!file.sha1.isEmpty() && arg_sha1 != file.sha1.toLower()))
    {
        mf_fail(tr("%1 was damaged while downloading. Try again.").arg(name));
        return;
    }

    //Replaces in one step, as another client may be reading the old file
    std::error_code error;
    std::filesystem::rename(QFileInfo(arg_partialPath).filesystemFilePath(),
                            QFileInfo(file.path).filesystemFilePath(), error);

    //Windows refuses while a game has the file open, which then got it first
    if(error && QFileInfo(file.path).size() != size)
    {
        mf_fail(tr("Couldn't save %1: %2. Close any running game and try again.")
                    .arg(name, QString::fromLocal8Bit(error.message())));
        return;
    }

    m_done += qMax<qint64>(0, file.size) - arg_transfer.received;
    mf_fill();
}

void GameFileDownloader::mf_fail(const QString& arg_reason)
{
    cancel();
    qCWarning(NETWORK) << "Game files:" << arg_reason;
    emit failed(arg_reason);
}
