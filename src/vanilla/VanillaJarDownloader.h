//---------------------------------------------------------------------------
// Filename: VanillaJarDownloader.h
// Author: Charles Bassani
// Description: Downloads vanilla jar files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "src/flavor/FlavorJarDownloader_Base.h"
#include "src/network/NetworkTicket.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VanillaJarDownloader : public FlavorJarDownloader_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit VanillaJarDownloader(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void download(const QString& arg_version,
                  const QString& arg_destination,
                  const FlavorInfo& arg_flavorInfo = {}) override;
    void cancel() override;
    bool isDownloading() override;

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_onVanillaManifestFetched(const QByteArray& arg_manifest,
                                     const QString& arg_destination,
                                     const QString& arg_version);
    void mf_onVersionManifestFetched(const QByteArray& arg_manifest,
                                     const QString& arg_destination);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    NetworkTicket* mp_ticket;
    bool m_downloading = false;

private slots:
    //-----------------------------------------------------------------------
    // Private Slots
    //-----------------------------------------------------------------------
    void ms_onProgressChanged(qint64 arg_received, qint64 arg_total);
    void ms_onJarDownloaded();
    void ms_onFetchFailed(const QString& arg_reason);
};

