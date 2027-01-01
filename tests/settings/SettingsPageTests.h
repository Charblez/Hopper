//---------------------------------------------------------------------------
// Filename: SettingsPageTests.h
// Author: Charles Bassani
// Description: The settings page end to end: drafts, validation,
//              persistence, and server management through real QML
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class SettingsPageTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void settingsPage();
    void mixedCaseThemeLoads();
};
