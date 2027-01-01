//---------------------------------------------------------------------------
// Filename: ConsoleLogTests.h
// Author: Charles Bassani
// Description: Player tracking, console filtering and log file reading
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ConsoleLogTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void playerTrackerAndConsoleDocument();
    void consoleDocumentIncrementalAndActive();
    void logReading();
    void liveLogIncrementalTailingAndFilesModel();
    void asyncGzipLogLoadingAndCancellation();
};
