//---------------------------------------------------------------------------
// Filename: VersionProfileTests.h
// Author: Charles Bassani
// Description: Reading and merging game version files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class VersionProfileTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void mavenPaths();
    void rules();
    void newFormat();
    void oldFormat();
    void librariesWithoutDownloads();
    void addsLoader();
    void oldLoaderReplacesArguments();
};
