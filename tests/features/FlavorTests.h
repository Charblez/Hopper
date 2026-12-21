//---------------------------------------------------------------------------
// Filename: FlavorTests.h
// Author: Charles Bassani
// Description: Version comparison and flavor manifest parsing, fed the
//              shapes the live APIs return
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FlavorTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void versionUtils();
    void manifestParsers();
    void neoForgeVersionMapping();
};
