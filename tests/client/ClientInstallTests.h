//---------------------------------------------------------------------------
// Filename: ClientInstallTests.h
// Author: Charles Bassani
// Description: Installing a whole small game version from a fake Mojang
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QJsonObject>
#include <QScopedPointer>
#include <QTemporaryDir>

#include "tests/support/FakeHttpServer.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientInstallTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void init();
    void cleanup();
    void installsAndWorksOffline();
    void legacyAssets();
    void reusesLoaderProfile();
    void unknownVersion();
    void unsafeLibraryPath();
    void cancelAtEveryStage();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Serves a file and describes it the way Mojang's lists do
    QJsonObject mf_serve(const QString& path, const QByteArray& body);
    void mf_serveVersion(const QJsonObject& changes = {}, const QJsonObject& indexChanges = {});

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QScopedPointer<QTemporaryDir> mp_folder;
    QScopedPointer<FakeHttpServer> mp_server;
};
