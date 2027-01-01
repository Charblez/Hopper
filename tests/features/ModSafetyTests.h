//---------------------------------------------------------------------------
// Filename: ModSafetyTests.h
// Author: Charles Bassani
// Description: Regression tests for mod sidecar preservation, download URL
//              restrictions, size limits, and server locks
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModSafetyTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void sidecarPreservesCorruptMetadata();
    void manifestRestrictsUrlsAndPlayerLists();
    void downloaderEnforcesSizeAndHashLimits();
    void installerBlocksActiveServerMutations();
};
