//---------------------------------------------------------------------------
// Filename: GameFileDownloader.h
// Author: Charles Bassani
// Description: Downloads a list of game files, skipping the ones already
//              there and only moving the others into place once they check out
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QObject>
#include <QString>
#include <memory>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class NetworkTicket;

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct GameFile
{
    QString url;        //Empty when the file can only be checked
    QString path;       //Absolute
    QByteArray sha1;    //Hex, empty when unknown
    qint64 size = -1;
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class GameFileDownloader : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit GameFileDownloader(QObject* argp_parent = nullptr);
    ~GameFileDownloader() override;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Ends with finished or failed, unless cancelled. Stops at the first
    //failure; files that are done stay. A path listed twice is used once.
    void start(const QList<GameFile>& arg_files);
    void cancel();

private:
    //-----------------------------------------------------------------------
    // Private Types
    //-----------------------------------------------------------------------
    struct Check;

    struct Transfer
    {
        GameFile file;
        int attempt = 1;
        qint64 received = 0;
    };

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onChecked();
    void mf_fill();
    void mf_fetch(Transfer arg_transfer);
    void mf_onProgress(NetworkTicket* argp_ticket, qint64 arg_received, qint64 arg_total);
    void mf_onWritten(const Transfer& arg_transfer, const QString& arg_partialPath, const QByteArray& arg_sha1);
    void mf_fail(const QString& arg_reason);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    std::shared_ptr<Check> mp_check;
    QList<Transfer> m_queue;
    QHash<NetworkTicket*, Transfer> m_transfers;
    qint64 m_done = 0;
    qint64 m_total = 0;
    QElapsedTimer m_sinceProgress;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    //Bytes over all files that had to be downloaded
    void progress(qint64 arg_done, qint64 arg_total);
    void finished();
    void failed(const QString& arg_reason);
};
