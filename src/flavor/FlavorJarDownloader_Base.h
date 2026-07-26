//---------------------------------------------------------------------------
// Filename: FlavorJarDownloader_Base.h
// Author: Charles Bassani
// Description: Base class for jar downloader classes
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FlavorJarDownloader_Base : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //---------------------------------------------------------------------------
    // Public Constructors/Destructor
    //---------------------------------------------------------------------------
    explicit FlavorJarDownloader_Base(QObject* argp_parent = nullptr)
        : QObject(argp_parent) {};
    virtual ~FlavorJarDownloader_Base() = default;

    //-----------------------------------------------------------------------
    // Virtual Public Functions
    //-----------------------------------------------------------------------
    virtual void download(const QString& arg_version,
                          const QString& arg_destination,
                          const FlavorInfo& arg_flavorInfo) = 0;
    virtual void cancel() = 0;
    virtual bool isDownloading() = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void progress(qint64 arg_received, qint64 arg_total);
    void jarDownloaded();
    void jarDownloadFailed(const QString& arg_reason);
    void jarDownloadCancelled();
};
