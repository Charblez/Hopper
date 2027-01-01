//---------------------------------------------------------------------------
// Filename: CommandTreeTests.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "CommandTreeTests.h"
//---------------------------------------------------------------------------

#include <QDir>
#include <QStandardPaths>
#include <QtTest>

#include "src/console/CommandDataManager.h"
#include "src/console/CommandTree.h"
#include "src/server/Server.h"
#include "tests/support/TestFiles.h"

//---------------------------------------------------------------------------
// Tests
//---------------------------------------------------------------------------
void CommandTreeTests::commandTree()
{
    const QByteArray commands = R"({"type":"root","children":{
        "gamemode":{"type":"literal","children":{"mode":{"type":"argument","parser":"minecraft:gamemode",
            "children":{"target":{"type":"argument","parser":"minecraft:entity"}}}}},
        "give":{"type":"literal","children":{"targets":{"type":"argument","parser":"minecraft:entity",
            "children":{"item":{"type":"argument","parser":"minecraft:item_stack"}}}}},
        "tell":{"type":"literal","children":{"targets":{"type":"argument","parser":"minecraft:entity"}}},
        "msg":{"type":"literal","redirect":["tell"]},
        "gamerule":{"type":"literal","children":{"keep_inventory":{"type":"literal",
            "children":{"value":{"type":"argument","parser":"brigadier:bool"}}}}}}})";
    const QByteArray registries = R"({"minecraft:item":{"entries":{"minecraft:stone":{},"minecraft:diamond_sword":{}}}})";

    CommandTree tree;
    QVERIFY(tree.load(commands, registries));
    QCOMPARE(tree.suggest("game"), QStringList({"gamemode", "gamerule"}));
    //Prefix matches rank ahead of other matches
    QCOMPARE(tree.suggest("/gamemode c"), QStringList({"creative", "spectator"}));
    QCOMPARE(tree.suggest("gamemode creative ", {"Steve"}), QStringList({"Steve", "@a", "@p", "@r", "@s", "@e"}));
    QCOMPARE(tree.suggest("give @p sword"), QStringList({"minecraft:diamond_sword"}));
    QCOMPARE(tree.suggest("msg ", {"Alex"}).first(), QString("Alex"));
    QCOMPARE(tree.suggest("gamerule keepInv"), QStringList({"keepInventory"}));
    QCOMPARE(tree.suggest("gamerule keepInventory "), QStringList({"true", "false"}));
    QVERIFY(tree.suggest("unknown thing").isEmpty());

    QCOMPARE(CommandTree::complete("/gamemode cr", "creative"), QString("/gamemode creative "));
    QCOMPARE(CommandTree::complete("/gam", "gamemode"), QString("/gamemode "));
    QCOMPARE(CommandTree::fallbackSuggestions("weat"), QStringList({"weather"}));
    QVERIFY(CommandTree::fallbackSuggestions("say ").isEmpty());
    QVERIFY(!tree.load("not json", {}));

    //Built-in fallback offers general options immediately when a param starts
    QCOMPARE(CommandTree::fallbackSuggestions("weather "), QStringList({"clear", "rain", "thunder"}));
    QCOMPARE(CommandTree::fallbackSuggestions("gamemode "), QStringList({"survival", "creative", "adventure", "spectator"}));
    QCOMPARE(CommandTree::fallbackSuggestions("give Steve minecraft:diamond "), QStringList({"1", "16", "64"}));

    //Online players rank ahead of offline known players and selectors; player-only omits @e
    const auto kickRich = CommandTree::fallbackTree().suggestRich("kick ", {"Steve"}, {"Alex", "Steve"});
    QVERIFY(kickRich.size() >= 3);
    QCOMPARE(kickRich[0].text, QString("Steve"));
    QCOMPARE(kickRich[0].kind, QString("player"));
    QCOMPARE(kickRich[1].text, QString("Alex"));
    QCOMPARE(kickRich[1].kind, QString("offline"));
    QStringList kickNames;
    for(const auto& item : kickRich) kickNames << item.text;
    QVERIFY(kickNames.contains("@a"));
    QVERIFY(!kickNames.contains("@e"));

    //Modern minecraft:resource registry parser + parameter hints + ghost suffix
    const QByteArray modernCommands = R"({"type":"root","children":{
        "effect":{"type":"literal","children":{"give":{"type":"literal","children":{
            "targets":{"type":"argument","parser":"minecraft:entity","properties":{"amount":"multiple","type":"entities"},
                "children":{"effect":{"type":"argument","parser":"minecraft:resource","properties":{"registry":"minecraft:mob_effect"}}}}}}}}}})";
    const QByteArray modernRegistries = R"({"minecraft:mob_effect":{"entries":{"minecraft:speed":{},"minecraft:night_vision":{}}}})";
    CommandTree modernTree;
    QVERIFY(modernTree.load(modernCommands, modernRegistries));
    QCOMPARE(modernTree.suggest("effect give Steve "), QStringList({"minecraft:speed", "minecraft:night_vision"}));

    const auto hint = CommandTree::fallbackTree().parameterHint("give Steve ");
    QCOMPARE(hint.command, QString("give"));
    QCOMPARE(hint.activeName, QString("<item>"));
    QCOMPARE(CommandTree::ghostSuffix("gamemode cr", "creative"), QString("eative"));
    QCOMPARE(CommandTree::ghostSuffix("gamemode ", "creative"), QString());
}

void CommandTreeTests::loadRejectsMalformedCommands_data()
{
    QTest::addColumn<QByteArray>("commands");
    QTest::newRow("empty") << QByteArray();
    QTest::newRow("truncated") << QByteArray(R"({"type":"root","children":{"give":)");
    QTest::newRow("array") << QByteArray("[]");
    QTest::newRow("no children") << QByteArray(R"({"type":"root"})");
    QTest::newRow("children is an array") << QByteArray(R"({"children":[]})");
}

void CommandTreeTests::loadRejectsMalformedCommands()
{
    QFETCH(QByteArray, commands);

    CommandTree tree;
    QString error;
    QVERIFY(!tree.load(commands, {}, &error));
    QVERIFY(!error.isEmpty());
    QVERIFY(tree.isEmpty());
    //An empty tree answers from the built-in one
    QCOMPARE(tree.suggest("weather "), CommandTree::fallbackSuggestions("weather "));

    //A failed reload keeps the working tree
    QVERIFY(tree.load(R"({"children":{"custom":{"type":"literal"}}})", {}));
    QVERIFY(!tree.load(commands, {}));
    QCOMPARE(tree.suggest("cus"), QStringList({"custom"}));
}

void CommandTreeTests::loadToleratesBadRegistries()
{
    const QByteArray commands = R"({"children":{"summon":{"type":"literal","children":{
        "entity":{"type":"argument","parser":"minecraft:entity_summon"}}}}})";
    for(const QByteArray& registries : {QByteArray(), QByteArray("not json"), QByteArray("[]"),
                                        QByteArray(R"({"minecraft:entity_type":{"entries":[]}})")})
    {
        CommandTree tree;
        QVERIFY2(tree.load(commands, registries), registries.constData());
        QCOMPARE(tree.suggest("sum"), QStringList({"summon"}));
        QVERIFY2(tree.suggest("summon ").isEmpty(), registries.constData());
    }
}

void CommandTreeTests::brokenRedirectOffersNothing()
{
    CommandTree tree;
    QVERIFY(tree.load(R"({"children":{"alias":{"type":"literal","redirect":["missing"]},
                                      "self":{"type":"literal","redirect":["self"]}}})", {}));
    QCOMPARE(tree.suggest("ali"), QStringList({"alias"}));
    QVERIFY(tree.suggest("alias ").isEmpty());
    QVERIFY(tree.suggest("self ").isEmpty());
}

void CommandTreeTests::ranking()
{
    CommandTree tree;
    QVERIFY(tree.load(R"({"children":{
        "restart":{"type":"literal"}, "save-start":{"type":"literal"},
        "start":{"type":"literal"}, "stop":{"type":"literal"},
        "tell":{"type":"literal","children":{"targets":{"type":"argument","parser":"minecraft:entity"}}}}})", {}));

    //Prefix, then word boundary, then anywhere
    QCOMPARE(tree.suggest("start"), QStringList({"start", "save-start", "restart"}));
    QCOMPARE(tree.suggest("START"), QStringList({"start", "save-start", "restart"}));
    QVERIFY(tree.suggest("startx").isEmpty());

    //Online before offline, each player once whatever the case, blanks dropped
    const auto players = tree.suggestRich("tell s", {"Steve", ""}, {"STEVE", "Sam", " "});
    QCOMPARE(players.size(), 3);
    QCOMPARE(players[0].text, QString("Steve"));
    QCOMPARE(players[0].kind, QString("player"));
    QCOMPARE(players[1].text, QString("Sam"));
    QCOMPARE(players[1].kind, QString("offline"));
    QCOMPARE(players[2].text, QString("@s"));
}

void CommandTreeTests::suggestionLimit()
{
    QStringList players;
    for(int i = 0; i < 200; ++i) players.append(QString("Player%1").arg(i));
    const QStringList suggestions = CommandTree::fallbackSuggestions("kick ", players);
    QCOMPARE(suggestions, players.first(50));
}

void CommandTreeTests::completeAndGhostSuffix_data()
{
    QTest::addColumn<QString>("input");
    QTest::addColumn<QString>("suggestion");
    QTest::addColumn<QString>("completed");
    QTest::addColumn<QString>("ghost");
    QTest::newRow("empty input") << "" << "give" << "give" << "";
    QTest::newRow("only a slash") << "/" << "give" << "/give" << "";
    QTest::newRow("slash prefix") << "/gi" << "give" << "/give" << "ve";
    QTest::newRow("case differs") << "GI" << "give" << "give" << "ve";
    QTest::newRow("whole word typed") << "give" << "give" << "give" << "";
    QTest::newRow("matches mid-word") << "give Steve sword" << "minecraft:diamond_sword"
                                      << "give Steve minecraft:diamond_sword" << "";
    QTest::newRow("repeated spaces") << "gamemode  cr" << "creative" << "gamemode  creative" << "eative";
    QTest::newRow("no suggestion") << "gi" << "" << "" << "";
}

void CommandTreeTests::completeAndGhostSuffix()
{
    QFETCH(QString, input);
    QFETCH(QString, suggestion);
    QTEST(CommandTree::complete(input, suggestion, false), "completed");
    QTEST(CommandTree::ghostSuffix(input, suggestion), "ghost");
}

void CommandTreeTests::parameterHintEdges()
{
    const CommandTree& tree = CommandTree::fallbackTree();
    for(const char* input : {"", "/", "   ", "give", "nosuchcommand "})
    {
        const auto hint = tree.parameterHint(input);
        QVERIFY2(hint.command.isEmpty(), input);
        QCOMPARE(hint.activeIndex, -1);
    }

    //A command that takes nothing more has no active parameter
    const auto stop = tree.parameterHint("/stop ");
    QCOMPARE(stop.command, QString("stop"));
    QVERIFY(stop.executable);
    QCOMPARE(stop.activeIndex, -1);
}

void CommandTreeTests::compactionAsyncAndLruEviction()
{
    QCOMPARE(CommandDataManager::MAX_RESIDENT_VERSIONS, 1);

    //Compact tree preserves behavior after std::move
    CommandTree src;
    QVERIFY(src.load(R"({"children":{"alpha":{"type":"literal"},"beta":{"type":"literal"}}})", {}));
    QVERIFY(src.nodeCount() == 3);
    CommandTree moved = std::move(src);
    QCOMPARE(moved.suggest("al"), QStringList({"alpha"}));
    QCOMPARE(moved.nodeCount(), qsizetype(3));

    QStandardPaths::setTestModeEnabled(true);
    const QString v1 = QStringLiteral("1.20.99");
    const QString v2 = QStringLiteral("1.21.99");
    const QDir dir1(CommandDataManager::cacheDir(v1));
    const QDir dir2(CommandDataManager::cacheDir(v2));
    QVERIFY(dir1.mkpath("."));
    QVERIFY(dir2.mkpath("."));
    writeFile(dir1.filePath("commands.json"), R"({"children":{"vone":{"type":"literal"}}})");
    writeFile(dir2.filePath("commands.json"), R"({"children":{"vtwo":{"type":"literal"}}})");

    Server s1;
    VersionInfo vi1;
    vi1.version = v1;
    s1.setVersionInfo(vi1);
    Server s2;
    VersionInfo vi2;
    vi2.version = v2;
    s2.setVersionInfo(vi2);

    CommandDataManager& mgr = CommandDataManager::instance();
    mgr.ensure(s1);
    QTRY_COMPARE_WITH_TIMEOUT(mgr.state(v1), CommandDataManager::eState::READY, 5000);
    QVERIFY(mgr.tree(v1) != nullptr);
    QCOMPARE(mgr.tree(v1)->suggest("von"), QStringList({"vone"}));

    //Loading a second version must evict the first (MAX_RESIDENT_VERSIONS == 1)
    mgr.ensure(s2);
    QTRY_COMPARE_WITH_TIMEOUT(mgr.state(v2), CommandDataManager::eState::READY, 5000);
    QVERIFY(mgr.tree(v2) != nullptr);
    QVERIFY(mgr.tree(v1) == nullptr);
    QCOMPARE(mgr.tree(v2)->suggest("vtw"), QStringList({"vtwo"}));

    QDir(CommandDataManager::cacheDir(v1)).removeRecursively();
    QDir(CommandDataManager::cacheDir(v2)).removeRecursively();
}
