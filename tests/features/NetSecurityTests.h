//---------------------------------------------------------------------------
// Filename: NetSecurityTests.h
// Author: Charles Bassani
// Description: Regression tests for settings backups, OS keychain storage,
//              UPnP URL validation and non-blocking UPnP shutdown
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class NetSecurityTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void settingsBackupOnCorrupt();
    void secretStoreAndMigration();
    void upnpUrlValidation();
    void upnpHandlerNonBlockingShutdown();
};
