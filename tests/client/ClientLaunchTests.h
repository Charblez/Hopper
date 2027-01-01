//---------------------------------------------------------------------------
// Filename: ClientLaunchTests.h
// Author: Charles Bassani
// Description: The commands that start new, old and modded clients
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QScopedPointer>
#include <QTemporaryDir>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ClientLaunchTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void init();
    void cleanup();
    void newVersion();
    void oldVersion();
    void joinsServer_data();
    void joinsServer();
    void forgeIgnoresGameJar();
    void hidesToken();
    void refusesIncompleteInstall();

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QScopedPointer<QTemporaryDir> mp_folder;
};
