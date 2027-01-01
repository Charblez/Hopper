//---------------------------------------------------------------------------
// Filename: ModsTests.h
// Author: Charles Bassani
// Description: The Mods/Plugins tab the mod browser's search filters
//              and how project pages are turned into rich text
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QString>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class DashboardFixture;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ModsTests : public QObject
{
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ModsTests(DashboardFixture& fixture);

private slots:
    //-----------------------------------------------------------------------
    // Tests
    //-----------------------------------------------------------------------
    void initTestCase();
    void modsTab();
    void modBrowserServerSideFilter();
    void modBrowserToolbarAndScrolling();
    void modPageText_data();
    void modPageText();
    void hostileModPages();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    //Runs a function of ModHtml.js for a page 400 pixels wide
    QString mf_modHtml(const char* function, const QString& page);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    DashboardFixture& m_fixture;
};
