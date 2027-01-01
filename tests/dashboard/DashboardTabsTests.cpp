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

    //General and Properties share one set of edits and one save bar
    const QString propertiesPath = m_fixture.server()->serverDir().filePath("server.properties");
    auto* edits = findObject(page.data(), "dashboardEdits");
    auto* motdLine = findObject(page.data(), "motdLineOne");
    auto* message = qobject_cast<QQuickItem*>(findObject(page.data(), "saveBarMessage"));
    QVERIFY(edits && motdLine && message);
    QCOMPARE(motdLine->property("text").toString(), QString("&aSurvival &7World"));
    QVERIFY(!edits->property("dirty").toBool());
    QVERIFY(!message->isVisible());

    motdLine->setProperty("text", "&bWelcome");
    openTab("Properties");
    QVERIFY(findObject(page.data(), "serverPropertiesTab"));
    auto* difficulty = findObject(page.data(), "property_difficulty");
    QVERIFY(difficulty);
    QVERIFY(findObject(page.data(), "property_level-type"));
    QVERIFY(!findObject(page.data(), "property_motd"));
    QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "hard")));
    QCOMPARE(edits->property("changes").toStringList(), QStringList({"Difficulty", "MOTD"}));
    QTRY_VERIFY(message->isVisible());
    QCOMPARE(message->property("text").toString(), QString("Unsaved: Difficulty, MOTD"));
    capture(window, "dashboard-properties");

    QVERIFY(QMetaObject::invokeMethod(findObject(page.data(), "saveButton"), "click"));
    QVERIFY(!edits->property("dirty").toBool());
    QCOMPARE(ServerPropertiesFile::value(propertiesPath, "difficulty"), QString("hard"));
    QCOMPARE(ServerPropertiesFile::value(propertiesPath, "motd"),
             QString(QChar(0x00A7)) + "bWelcome\n" + QChar(0x00A7) + "6Since 2024");
    QTRY_VERIFY(!message->isVisible());

    //Switching tabs keeps drafts, and Discard drops them everywhere
    QVERIFY(QMetaObject::invokeMethod(difficulty, "edit", Q_ARG(QVariant, "peaceful")));
    motdLine->setProperty("text", "&cGone");
    openTab("Files");
    QVERIFY(findObject(page.data(), "instanceFilesTab"));
    capture(window, "dashboard-files");
    QCOMPARE(edits->property("changes").toStringList(), QStringList({"Difficulty", "MOTD"}));
    QVERIFY(QMetaObject::invokeMethod(findObject(page.data(), "discardButton"), "click"));
    QVERIFY(!edits->property("dirty").toBool());
    QCOMPARE(motdLine->property("text").toString(), QString("&bWelcome"));
    QCOMPARE(difficulty->property("value").toString(), QString("hard"));

    //Files: log viewer shows the newest file, levels filter
    openTab("Files");
    auto* filesTab = findObject(page.data(), "instanceFilesTab");
    QVERIFY(filesTab);
    auto* logsTab = findObject(filesTab, "instanceLogsTab");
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
