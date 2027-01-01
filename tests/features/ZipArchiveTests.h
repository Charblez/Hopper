//---------------------------------------------------------------------------
// Filename: ZipArchiveTests.h
// Author: Charles Bassani
// Description: Zip reading and extraction, including hostile and corrupt
//              archives
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ZipArchiveTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void roundTrip();
    void safePaths_data();
    void safePaths();
    void extractRejectsUnsafePaths_data();
    void extractRejectsUnsafePaths();
    void openRejectsUnreadableArchives_data();
    void openRejectsUnreadableArchives();
    void extractRejectsDamagedEntries_data();
    void extractRejectsDamagedEntries();
    void extractRejectsArchivesLargerThanTheDrive();
    void extractEnforcesLimitsAndCancel();
    void packsCannotReplaceHoppersFiles_data();
    void packsCannotReplaceHoppersFiles();
    void playerListFilesRefusedInArchiveAndOverrides();
};
