//---------------------------------------------------------------------------
// Filename: ModWorkflowTests.h
// Author: Charles Bassani
// Description: Tests for mod update checks, metadata matching, conflicts, and
//              CurseForge install and modpack reply handling
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModWorkflowTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void updateCheckerEvaluatesReplies();
    void metadataMatchingAndConflicts();
    void curseForgeTasksAndPackReplies();
};
