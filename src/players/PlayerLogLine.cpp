//---------------------------------------------------------------------------
// Filename: PlayerLogLine.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerLogLine.h"
//---------------------------------------------------------------------------

#include <QRegularExpression>

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //Floodgate marks Bedrock players with a prefix, "." unless changed
#define PLAYER_NAME R"([.+*]?[A-Za-z0-9_]{1,32})"

    //ANSI CSI sequences and Minecraft § formatting codes
    const QRegularExpression k_ansiRegex(QStringLiteral(R"(\x1B\[[0-9;?]*[ -/]*[@-~])"));
    const QRegularExpression k_sectionCodeRegex(QStringLiteral(R"(§[0-9A-FK-ORa-fk-or])"));

    //"[12:00:00] [Server thread/INFO]: ", "[12:00:00 INFO]: " and the extra
    //"[minecraft/MinecraftServer]" that Forge and NeoForge print
    const QRegularExpression k_prefixRegex(QStringLiteral(R"(^(?:\[[^\]]*\]\s*)+:\s*)"));

    //Minecraft 26.3+ prefixes server broadcasts with "System chat: "
#define SYSTEM_CHAT R"((?:System chat:\s+)?)"

    //"Steve joined the game", "Steve (formerly known as OldName) joined the game"
    const QRegularExpression k_joinRegex(
        QStringLiteral("^" SYSTEM_CHAT "(" PLAYER_NAME R"()(?:\s+\(formerly known as [^)]+\))?\s+joined the game\.?$)"));
    const QRegularExpression k_leaveRegex(
        QStringLiteral("^" SYSTEM_CHAT "(" PLAYER_NAME R"()\s+left the game\.?$)"));

    //"<Steve> hello", or "[Not Secure] <Steve> hello" for unsigned chat
    const QRegularExpression k_chatRegex(
        QStringLiteral(R"(^(?:\[Not Secure\]\s*)?<()" PLAYER_NAME R"()>\s+(.+)$)"));

    //"There are 2 of a max of 20 players online: Steve, Alex"
    const QRegularExpression k_listRegex(
        QStringLiteral("^" SYSTEM_CHAT R"(There are \d+ of a max of \d+ players online:\s*(.*)$)"));

    //"UUID of player Steve is 069a79f4-44e9-4726-a5be-fca90e38aaf5"
    const QRegularExpression k_uuidRegex(
        QStringLiteral("^UUID of player (" PLAYER_NAME R"() is ([0-9a-fA-F-]{32,36})$)"));

    //Trailing " (uuid)" printed by `/list uuids`
    const QRegularExpression k_uuidSuffixRegex(QStringLiteral(R"(\s+\([0-9a-fA-F-]+\)\s*$)"));

    QStringList sf_listedNames(const QString& arg_tail)
    {
        QStringList names;
        const QStringList parts = arg_tail.split(',', Qt::SkipEmptyParts);
        for(QString name : parts)
        {
            name.remove(k_uuidSuffixRegex);
            name = name.trimmed();
            if(!name.isEmpty()) names.append(name);
        }
        return names;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
PlayerLogLine PlayerLogLine::parse(const QString& arg_line)
{
    const QString line = stripFormatting(arg_line).trimmed();
    const QRegularExpressionMatch prefix = k_prefixRegex.match(line);
    if(!prefix.hasMatch()) return {};
    const QString message = line.mid(prefix.capturedLength());

    PlayerLogLine result;
    if(const auto chat = k_chatRegex.match(message); chat.hasMatch())
    {
        result.type = CHAT;
        result.name = chat.captured(1);
        result.text = chat.captured(2);
    }
    else if(const auto join = k_joinRegex.match(message); join.hasMatch())
    {
        result.type = JOINED;
        result.name = join.captured(1);
    }
    else if(const auto leave = k_leaveRegex.match(message); leave.hasMatch())
    {
        result.type = LEFT;
        result.name = leave.captured(1);
    }
    else if(const auto uuid = k_uuidRegex.match(message); uuid.hasMatch())
    {
        result.type = UUID;
        result.name = uuid.captured(1);
        result.text = uuid.captured(2);
    }
    else if(const auto list = k_listRegex.match(message); list.hasMatch())
    {
        result.type = ONLINE_LIST;
        result.names = sf_listedNames(list.captured(1));
    }
    return result;
}

QString PlayerLogLine::stripFormatting(const QString& arg_line)
{
    QString out = arg_line;
    out.remove(k_ansiRegex);
    out.remove(k_sectionCodeRegex);
    return out;
}
