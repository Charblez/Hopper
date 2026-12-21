//---------------------------------------------------------------------------
// Filename: PlayerDataTests.h
// Author: Charles Bassani
// Description: Reading, merging and editing a server's players
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PlayerDataTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void logLines_data();
    void logLines();
    void commandsStayOnOneLine();
    void listFilesKeepOtherEntries();
    void historyCountsSessions();
    void unreadableHistoryIsMovedAside();
    void playersAreMergedOnce();
    void sortingAndFilters();
    void editingStoppedServer();
    void skinDownloads();
};
