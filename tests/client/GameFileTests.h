//---------------------------------------------------------------------------
// Filename: GameFileTests.h
// Author: Charles Bassani
// Description: Downloading, checking and keeping game files and Java
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QScopedPointer>
#include <QTemporaryDir>

#include "tests/support/FakeHttpServer.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class GameFileTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void init();
    void cleanup();
    void downloadsOnlyWhatIsMissing();
    void refusesDamagedFile();
    void retriesServerErrors();
    void namesMissingFile();
    void cancelKeepsNothingBehind();
    void installsJavaRuntime();
    void refusesUnsafeRuntime_data();
    void refusesUnsafeRuntime();
    void runtimePlatforms();
    void usesExactInstalledJava();

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QScopedPointer<QTemporaryDir> mp_folder;
    QScopedPointer<FakeHttpServer> mp_server;
};
