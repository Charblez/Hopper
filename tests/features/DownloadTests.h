//---------------------------------------------------------------------------
// Filename: DownloadTests.h
// Author: Charles Bassani
// Description: Download integrity, redirect, size limit, Retry-After and
//              timeout checks against local HTTP servers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class DownloadTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void downloadIntegrity();
    void mavenSidecarVerification();
    void crossOriginRedirectStripsSensitiveHeaders();
    void replySizeLimit();
    void retryAfterCap();
    void downloaderTimeouts();
};
