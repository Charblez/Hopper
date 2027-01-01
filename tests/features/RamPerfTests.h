//---------------------------------------------------------------------------
// Filename: RamPerfTests.h
// Author: Charles Bassani
// Description: Regression tests for Track B RAM caps, LRU caches, watcher
//              filtering, enricher shutdown, and network disk cache policy
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class RamPerfTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void playerActivityBoundsChatAndUuids();
    void playerHistoryEnforcesCapAndIndexes();
    void playerSkinsSharedAndBounded();
    void playerListFileRejectsOver4MiB();
    void watchersIgnoreUnrelatedDirectoryChanges();
    void installedModsModelBatchesFilter();
    void modBrowserCapsHitsAndProjectIdAt();
    void modSidecarRoundTripAndEnricherShutdown();
    void networkDiskCacheSkipsSensitiveHeaders();
};
