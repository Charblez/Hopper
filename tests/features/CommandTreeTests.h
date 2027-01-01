//---------------------------------------------------------------------------
// Filename: CommandTreeTests.h
// Author: Charles Bassani
// Description: Console command suggestions, completion and syntax hints
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class CommandTreeTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void commandTree();
    void loadRejectsMalformedCommands_data();
    void loadRejectsMalformedCommands();
    void loadToleratesBadRegistries();
    void brokenRedirectOffersNothing();
    void ranking();
    void suggestionLimit();
    void completeAndGhostSuffix_data();
    void completeAndGhostSuffix();
    void parameterHintEdges();
    void compactionAsyncAndLruEviction();
};
