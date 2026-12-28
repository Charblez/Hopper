//---------------------------------------------------------------------------
// Filename: PropertiesTests.h
// Author: Charles Bassani
// Description: server.properties reading, writing and staging, and MOTD
//              formatting
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class PropertiesTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void propertiesFile();
    void propertiesModel();
    void motdFormatter();
};
