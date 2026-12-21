//---------------------------------------------------------------------------
// Filename: DashboardTabsTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "DashboardTabsTests.h"
//---------------------------------------------------------------------------

#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QtTest>

#include "src/properties/ServerPropertiesFile.h"
#include "src/server/Server.h"
#include "tests/support/DashboardFixture.h"
#include "tests/support/QmlTestUtils.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
DashboardTabsTests::DashboardTabsTests(DashboardFixture& fixture)
    : m_fixture(fixture) {}

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void DashboardTabsTests::initTestCase()
{
    m_fixture.setUp();
}

void DashboardTabsTests::dashboardTabs()
{
    QSignalSpy warnings(&m_fixture.engine(), &QQmlEngine::warnings);
    QQmlComponent component(&m_fixture.engine(), QUrl("qrc:/qt/qml/Hopper/qml/pages/ServerDashboardPage.qml"));
    QScopedPointer<QObject> page(component.createWithInitialProperties({{"server", QVariant::fromValue(m_fixture.server())}}));
    QVERIFY2(page, qPrintable(component.errorString()));

    QQuickWindow window;
    window.resize(1100, 780);
    auto* item = qobject_cast<QQuickItem*>(page.data());
    item->setParentItem(window.contentItem());
    item->setSize(window.size());
    window.show();
    QTest::qWait(150);
    capture(window, "dashboard-general");

    const auto openTab = [&](const QString& name) {
        QObject* button = findObject(page.data(), "dashboardTab" + name);
        QVERIFY2(button, qPrintable(name));
        QMetaObject::invokeMethod(button, "click");
        QTest::qWait(150);
    };

    //General: MOTD shows in editable form and saves on its own
    const QString propertiesPath = m_fixture.server()->serverDir().filePath("server.properties");
    auto* motdLine = findObject(page.data(), "motdLineOne");
    auto* motdProperties = findObject(page.data(), "motdProperties");
    QVERIFY(motdLine && motdProperties);
    QCOMPARE(motdLine->property("text").toString(), QString("&aSurvival &7World"));
    motdLine->setProperty("text", "&bWelcome");
    QVERIFY(motdProperties->property("dirty").toBool());
    QVERIFY(QMetaObject::invokeMethod(motdProperties, "save"));
    QVERIFY(!motdProperties->property("dirty").toBool());
    QCOMPARE(ServerPropertiesFile::value(propertiesPath, "motd"),
             QString(QChar(0x00A7)) + "bWelcome\n" + QChar(0x00A7) + "6Since 2024");

    //Properties: values decoded, MOTD left to General, edits stage and save
    openTab("Properties");
    auto* propertiesTab = findObject(page.data(), "serverPropertiesTab");
    QVERIFY(propertiesTab);
    auto* difficulty = findObject(page.data(), "property_difficulty");
    QVERIFY(difficulty);
    QVERIFY(findObject(page.data(), "property_level-type"));
    QVERIFY(!findObject(page.data(), "property_motd"));
    QVERIFY(!propertiesTab->property("dirty").toBool());
    capture(window, "dashboard-properties");

    QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "hard")));
    QVERIFY(propertiesTab->property("dirty").toBool());
    QVERIFY(QMetaObject::invokeMethod(propertiesTab, "save"));
    QVERIFY(!propertiesTab->property("dirty").toBool());
    QCOMPARE(ServerPropertiesFile::value(propertiesPath, "difficulty"), QString("hard"));
    QCOMPARE(ServerPropertiesFile::value(propertiesPath, "motd"),
             QString(QChar(0x00A7)) + "bWelcome\n" + QChar(0x00A7) + "6Since 2024");

    //Switching tabs keeps drafts
    QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "peaceful")));
    openTab("Files");
    QVERIFY(findObject(page.data(), "serverFilesTab"));
    capture(window, "dashboard-files");
    openTab("Properties");
    QVERIFY(propertiesTab->property("dirty").toBool());
    QVERIFY(QMetaObject::invokeMethod(propertiesTab, "revert"));
    QVERIFY(!propertiesTab->property("dirty").toBool());

    //Files: log viewer shows the newest file, levels filter
    openTab("Files");
    auto* filesTab = findObject(page.data(), "serverFilesTab");
    QVERIFY(filesTab);
    auto* logsTab = findObject(filesTab, "serverLogsTab");
    QVERIFY(logsTab);
    auto* logOutput = findObject(logsTab, "logTextViewOutput");
    QVERIFY(logOutput);
    QTRY_VERIFY(logOutput->property("text").toString().contains("Starting minecraft server"));
    capture(window, "dashboard-logs");

    //Console: disabled while stopped, basic suggestions available
    openTab("Console");
    auto* consoleTab = findObject(page.data(), "serverConsoleTab");
    QVERIFY(consoleTab);
    auto* commandField = findObject(consoleTab, "consoleCommandField");
    QVERIFY(commandField);
    QVERIFY(!commandField->property("enabled").toBool());
    capture(window, "dashboard-console");

    openTab("General");
    QVERIFY(findObject(page.data(), "serverJavaRuntime"));

    QVERIFY2(warnings.isEmpty(), qPrintable(warningsOf(warnings).join('\n')));
}
