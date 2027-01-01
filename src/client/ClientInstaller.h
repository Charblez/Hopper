//---------------------------------------------------------------------------
// Filename: ClientInstaller.h
// Author: Charles Bassani
// Description: Gets everything one launch needs: profile, jar, libraries,
//              assets, loader and Java, downloading only what is missing
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QString>

#include "VersionProfile.h"
#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ClientInstallRequest
{
    QString gameVersion;
    FlavorInfo flavorInfo;      //loader empty means the latest
    QString javaPath;           //Empty means the runtime Mojang names for the version
};

struct ClientInstallation
{
    VersionProfile profile;     //Loader already merged in
    FlavorInfo flavorInfo;      //With the loader that was installed
    QString clientJarPath;
    QString javaPath;
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientInstaller : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ClientInstaller(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Ends with finished or failed, unless cancelled. Works without a
    //connection when nothing is missing.
    void start(const ClientInstallRequest& arg_request);
    void cancel();

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void statusChanged(const QString& arg_status);
    void progress(qint64 arg_done, qint64 arg_total);
    void finished(const ClientInstallation& arg_installation);
    void failed(const QString& arg_reason);
};
