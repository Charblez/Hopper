//---------------------------------------------------------------------------
// Filename: UpnpPortMapper.h
// Author: Charles Bassani
// Description: UPnP gateway discovery and port mapping. Blocking; run it on
//              a worker thread.
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>
#include <atomic>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct UpnpResult
{
    bool ok = false;
    QString summary;            //One line for the user
    QString externalAddress;    //Router's public address, when known
    QStringList details;        //Per-step notes for the log
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class UpnpPortMapper
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    UpnpPortMapper() = delete;

    //Maps TCP and UDP to this computer on every gateway until one accepts
    static UpnpResult addMapping(quint16 arg_port,
                                 const QString& arg_description,
                                 const std::atomic_bool* argp_cancel = nullptr);

    //Removes the mappings, leaving ones that point at other devices alone
    static UpnpResult removeMapping(quint16 arg_port,
                                    const std::atomic_bool* argp_cancel = nullptr);
};
