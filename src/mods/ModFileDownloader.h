//---------------------------------------------------------------------------
// Filename: ModFileDownloader.h
// Author: Charles Bassani
// Description: Downloads one file at a time and only moves it into place once its
//              hash checks out
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QString>

#include "../network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
struct ModDownloadTask;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModFileDownloader : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr qint64 DEFAULT_MAX_FILE_BYTES = 256LL * 1024 * 1024;
    static constexpr qint64 DEFAULT_MAX_PACK_ARCHIVE_BYTES = 512LL * 1024 * 1024;

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModFileDownloader(QObject* argp_parent = nullptr);
    ~ModFileDownloader() override;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Overwrites arg_savePath, whose folder must exist
    void start(const ModDownloadTask& arg_task, const QString& arg_savePath);

    //Neither signal follows for a cancelled download
    void cancel();

    //Zero restores the per-task default limits above
    void setMaxDownloadBytes(qint64 arg_bytes);
    qint64 maxDownloadBytes() const;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<NetworkTicket> mp_ticket;
    qint64 m_maxDownloadBytes = 0;
    int m_generation = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void finished();
    void failed(const QString& arg_error);
};
