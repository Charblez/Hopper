//---------------------------------------------------------------------------
// Filename: ClientManagerTests.h
// Author: Charles Bassani
// Description: Creating, launching and deleting clients against a fake Mojang
//              server and a stand-in for the game
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <memory>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class Client;
class FakeHttpServer;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientManagerTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Setup
    //-----------------------------------------------------------------------
    void init();
    void cleanup();

    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void createsAndReloads();
    void editsAndDeletes();
    void needsSignIn();
    void launchesAndCloses();
    void reportsCrash();
    void reportsMissingFiles();
    void cancelsPreparing();
    void playsOnServer();
    void tokenStaysOutOfLog();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Created with this executable as its Java; null when that failed
    Client* mf_create(const QString& name, const QString& javaArgs = QString());

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    std::unique_ptr<QTemporaryDir> mp_folder;
    std::unique_ptr<FakeHttpServer> mp_server;
    std::unique_ptr<QSignalSpy> mp_actions;
};
