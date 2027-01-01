//---------------------------------------------------------------------------
// Filename: LoaderInstaller_Base.h
// Author: Charles Bassani
// Description: Turns a mod loader version into a launch profile, installing
//              any files it has to build itself
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QObject>
#include <QString>

#include "../flavor/FlavorInfo.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct LoaderInstallRequest
{
    QString gameVersion;
    QString loaderVersion;      //Empty means the recommended or latest one
    QString clientJarPath;      //Vanilla client jar, already downloaded
    QString javaPath;           //Runs installer steps
};

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class LoaderInstaller_Base : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Public Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit LoaderInstaller_Base(QObject* argp_parent = nullptr);

    //Null for flavors without a client loader
    static LoaderInstaller_Base* create(FlavorInfo::eFlavors arg_flavor, QObject* argp_parent);

    //Why clients of this version can't have the loader, empty when they can
    static QString unsupportedReason(FlavorInfo::eFlavors arg_flavor, const QString& arg_gameVersion);

    //Tests only: replaces Fabric's meta address or the loader's maven folder,
    //an empty address restores the default
    static void setBaseUrl(const QString& arg_url);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Ends with installed or failed, unless cancelled. Everything needed is
    //kept, so installing the same version again works without a connection.
    virtual void install(const LoaderInstallRequest& arg_request) = 0;
    virtual void cancel() = 0;

protected:
    //-----------------------------------------------------------------------
    // Protected Functions
    //-----------------------------------------------------------------------
    static QString mf_baseUrl(const QString& arg_default);

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void statusChanged(const QString& arg_status);
    void progress(qint64 arg_done, qint64 arg_total);

    //A profile in Mojang's format with inheritsFrom set. Its libraries may
    //still need downloading; the caller does that.
    void installed(const QJsonObject& arg_profile, const QString& arg_loaderVersion);
    void failed(const QString& arg_reason);
};
