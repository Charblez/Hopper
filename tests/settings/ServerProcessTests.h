//---------------------------------------------------------------------------
// Filename: ServerProcessTests.h
// Author: Charles Bassani
// Description: Console buffering, server launch arguments, failure
//              reporting, and detaching from a running server
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerProcessTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void consoleBuffer();
    void consoleBufferSqueezeAndDelta();
    void javaRuntimeTeardownSafety();
    void detachedProcessSurvivesParent();
    void launchArgumentsAndStop();
    void failedLaunchReportsDiagnostics();
    void shutdownStopsServersInParallelAndBounded();
    void transientWriteErrorDoesNotCrashRunningServer();
};
