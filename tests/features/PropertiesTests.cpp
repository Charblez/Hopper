//---------------------------------------------------------------------------
// Filename: PropertiesTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PropertiesTests.h"
//---------------------------------------------------------------------------

#include <QTemporaryDir>
#include <QtTest>

#include "src/properties/MotdFormatter.h"
#include "src/properties/ServerPropertiesFile.h"
#include "src/properties/ServerPropertiesModel.h"
#include "src/server/Server.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void PropertiesTests::propertiesFile()
{
    QTemporaryDir directory;
    const QString path = QDir(directory.path()).filePath("server.properties");
    writeFile(path, "#Minecraft server properties\r\n"
                    "level-type=minecraft\\:normal\r\n"
                    "motd=\\u00A7aHello\\nWorld\r\n"
                    "long-key = first \\\r\n    second\r\n"
                    "max-players=20\r\n");

    QList<ServerPropertiesFile::Entry> entries;
    QVERIFY(ServerPropertiesFile::read(path, entries));
    QCOMPARE(entries.size(), 4);
    QCOMPARE(entries[0].value, QString("minecraft:normal"));
    QCOMPARE(entries[1].value, QString(QChar(0x00A7)) + "aHello\nWorld");
    QCOMPARE(entries[2].key, QString("long-key"));
    QCOMPARE(entries[2].value, QString("first second"));

    QVERIFY(ServerPropertiesFile::write(path, {{"max-players", "50"},
                                               {"motd", QString(QChar(0x00A7)) + "cRed"},
                                               {"new-key", "a=b"}}));
    const QByteArray written = readFile(path);
    QVERIFY(written.startsWith("#Minecraft server properties\r\n"));
    QVERIFY(written.contains("level-type=minecraft\\:normal\r\n"));
    QVERIFY(written.contains("motd=\\u00A7cRed\r\n"));
    QVERIFY(written.contains("max-players=50\r\n"));
    QVERIFY(written.endsWith("new-key=a\\=b\r\n"));
    QCOMPARE(ServerPropertiesFile::value(path, "new-key"), QString("a=b"));
    QCOMPARE(ServerPropertiesFile::value(path, "missing", "fallback"), QString("fallback"));
}

void PropertiesTests::propertiesModel()
{
    QTemporaryDir directory;
    const QDir dir(directory.path());
    writeFile(dir.filePath("server.properties"), "difficulty=easy\npvp=true\nview-distance=10\nmystery-option=x\n");

    Server server;
    server.setServerDir(dir);
    ServerPropertiesModel model;
    model.setServer(&server);
    QVERIFY(model.exists());
    QCOMPARE(model.rowCount(), 4);

    //Grouped by category, unknown keys last
    QCOMPARE(model.data(model.index(0), ServerPropertiesModel::KEY_ROLE).toString(), QString("difficulty"));
    QCOMPARE(model.data(model.index(3), ServerPropertiesModel::KEY_ROLE).toString(), QString("mystery-option"));
    QCOMPARE(model.data(model.index(0), ServerPropertiesModel::TYPE_ROLE).toString(), QString("enum"));

    model.setValue("difficulty", "hard");
    QVERIFY(model.dirty());
    model.setValue("difficulty", "easy");
    QVERIFY(!model.dirty());

    model.setValue("pvp", "false");
    model.revert();
    QCOMPARE(model.value("pvp"), QString("true"));

    model.setValue("view-distance", "6");
    QVERIFY(model.save());
    QVERIFY(!model.dirty());
    QCOMPARE(ServerPropertiesFile::value(dir.filePath("server.properties"), "view-distance"), QString("6"));

    //Outside changes reload when there are no edits, and are flagged when there are
    QTest::qWait(50);
    QVERIFY(ServerPropertiesFile::write(dir.filePath("server.properties"), {{"pvp", "false"}}));
    QTRY_COMPARE(model.value("pvp"), QString("false"));
    model.setValue("difficulty", "normal");
    QVERIFY(ServerPropertiesFile::write(dir.filePath("server.properties"), {{"pvp", "true"}}));
    QTRY_VERIFY(model.changedOnDisk());
    QCOMPARE(model.value("difficulty"), QString("normal"));
}

void PropertiesTests::motdFormatter()
{
    const QString section(QChar(0x00A7));
    QCOMPARE(MotdFormatter::toEditable(section + "aHi " + section + "z"), "&aHi " + section + "z");
    QCOMPARE(MotdFormatter::fromEditable("&lBold &qno"), section + "lBold &qno");
    QCOMPARE(MotdFormatter::plainText(section + "6Gold" + section + "r!"), QString("Gold!"));

    const QString html = MotdFormatter::toHtml(section + "aGreen <b>\n" + section + "lBold");
    QVERIFY(html.contains("color:#55FF55"));
    QVERIFY(html.contains("&lt;b&gt;"));
    QVERIFY(html.contains("<br>"));
    QVERIFY(html.contains("font-weight:bold"));
}
