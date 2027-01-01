//---------------------------------------------------------------------------
// Filename: ModWebTests.h
// Author: Charles Bassani
// Description: Tests for ModHtml.js sanitisation and ModInstaller.qml failed
//              request state clearing
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModWebTests : public QObject
{
    Q_OBJECT

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void modHtmlSanitizerBlocksUnsafeContent();
    void modHtmlSanitizerAllowsSafeMarkupAndMarkdown();
    void modInstallerClearsFailedRequest();
};
