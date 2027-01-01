//---------------------------------------------------------------------------
// Filename: ServerSafetyTests.h
// Author: Charles Bassani
// Description: Creating, cancelling, deleting and resetting servers never
//              touches another server's files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QTemporaryDir>

class Server;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerSafetyTests : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();

    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void unsafeNamesNeverTouchOtherServers();
    void cancelAndDeleteDuringCreation();
    void metadataSurvivesReload();
    void firstRunRecognisesSplitOutput();
    void resetWorldRemovesDimensionsAndBlocksUnsafeNames();
    void firstRunTimesOut();
    void shutdownCancelsCreationAndCleansPartialFolder();
    void incompleteMarkerAllowsRecreatingFolder();
    void proxyPreservesPersistentIndexesRegisteredInLayoutAboutToBeChanged();
    void modpackInstallBlocksStartResetDeleteAndDirChange();

private:
    //-----------------------------------------------------------------------
    // Helpers
    //-----------------------------------------------------------------------
    QString mf_path(const QString& arg_relative) const;
    static Server* mf_lastServer();

    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    //The servers folder sits one level down so that a regression that follows
    //".." still can't delete anything outside this directory
    QTemporaryDir m_root;
};
