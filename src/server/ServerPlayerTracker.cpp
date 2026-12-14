//---------------------------------------------------------------------------
// Filename: ServerPlayerTracker.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPlayerTracker.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSet>
#include <algorithm>

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //ANSI CSI sequences and Minecraft § formatting codes
    const QRegularExpression k_ansiRegex(QStringLiteral(R"(\x1B\[[0-9;?]*[ -/]*[@-~])"));
    const QRegularExpression k_sectionCodeRegex(QStringLiteral(R"(§[0-9A-FK-ORa-fk-or])"));

    //"[12:00:00] [Server thread/INFO]: Steve joined the game"
    //"[12:00:00 INFO]: Steve (formerly known as OldName) joined the game"
    const QRegularExpression k_joinRegex(
        QStringLiteral(R"(:\s*([A-Za-z0-9_]{1,32})(?:\s+\(formerly known as [^)]+\))?\s+joined the game\s*$)"));

    //"[12:00:00] [Server thread/INFO]: Steve left the game"
    const QRegularExpression k_leaveRegex(
        QStringLiteral(R"(:\s*([A-Za-z0-9_]{1,32})\s+left the game\s*$)"));

    //"[12:00:00] [Server thread/INFO]: There are 2 of a max of 20 players online: Steve, Alex"
    const QRegularExpression k_listRegex(
        QStringLiteral(R"(:\s*There are \d+ of a max of \d+ players online:\s*(.*)$)"));

    //Strip trailing " (uuid)" emitted by `/list uuids`
    const QRegularExpression k_uuidSuffixRegex(QStringLiteral(R"(\s+\([0-9a-fA-F-]+\)\s*$)"));
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerPlayerTracker::processLine(const QString& arg_line)
{
    const QString clean = stripFormatting(arg_line).trimmed();
    if(clean.isEmpty()) return false;

    const QRegularExpressionMatch joinMatch = k_joinRegex.match(clean);
    if(joinMatch.hasMatch()) return mf_addPlayer(joinMatch.captured(1));

    const QRegularExpressionMatch leaveMatch = k_leaveRegex.match(clean);
    if(leaveMatch.hasMatch()) return mf_removePlayer(leaveMatch.captured(1));

    const QRegularExpressionMatch listMatch = k_listRegex.match(clean);
    if(listMatch.hasMatch())
    {
        QStringList parsed;
        const QString tail = listMatch.captured(1).trimmed();
        if(!tail.isEmpty())
        {
            const QStringList parts = tail.split(',', Qt::SkipEmptyParts);
            for(QString name : parts)
            {
                name.remove(k_uuidSuffixRegex);
                name = name.trimmed();
                if(!name.isEmpty()) parsed.append(name);
            }
        }
        return mf_replacePlayers(parsed);
    }

    return false;
}

void ServerPlayerTracker::clear()
{
    m_onlinePlayers.clear();
}

QStringList ServerPlayerTracker::onlinePlayers() const
{
    return m_onlinePlayers;
}

QStringList ServerPlayerTracker::knownPlayers(const QDir& arg_serverDir)
{
    static const QStringList k_files = {
        QStringLiteral("usercache.json"),
        QStringLiteral("ops.json"),
        QStringLiteral("whitelist.json"),
        QStringLiteral("banned-players.json")
    };

    QSet<QString> seenLower;
    QStringList names;

    for(const QString& fileName : k_files)
    {
        QFile file(arg_serverDir.filePath(fileName));
        if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) continue;

        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        if(!doc.isArray()) continue;

        const QJsonArray array = doc.array();
        for(const QJsonValue& value : array)
        {
            const QString name = value.toObject().value(QStringLiteral("name")).toString().trimmed();
            if(name.isEmpty()) continue;

            const QString lower = name.toLower();
            if(seenLower.contains(lower)) continue;
            seenLower.insert(lower);
            names.append(name);
        }
    }

    std::sort(names.begin(), names.end(), [](const QString& a, const QString& b) {
        return a.compare(b, Qt::CaseInsensitive) < 0;
    });
    return names;
}

QString ServerPlayerTracker::stripFormatting(const QString& arg_line)
{
    QString out = arg_line;
    out.remove(k_ansiRegex);
    out.remove(k_sectionCodeRegex);
    return out;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool ServerPlayerTracker::mf_addPlayer(const QString& arg_name)
{
    const QString trimmed = arg_name.trimmed();
    if(trimmed.isEmpty()) return false;

    for(QString& existing : m_onlinePlayers)
    {
        if(existing.compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            if(existing == trimmed) return false;
            existing = trimmed;
            return true;
        }
    }

    m_onlinePlayers.append(trimmed);
    return true;
}

bool ServerPlayerTracker::mf_removePlayer(const QString& arg_name)
{
    const QString trimmed = arg_name.trimmed();
    if(trimmed.isEmpty()) return false;

    for(qsizetype i = 0; i < m_onlinePlayers.size(); ++i)
    {
        if(m_onlinePlayers[i].compare(trimmed, Qt::CaseInsensitive) == 0)
        {
            m_onlinePlayers.removeAt(i);
            return true;
        }
    }
    return false;
}

bool ServerPlayerTracker::mf_replacePlayers(const QStringList& arg_players)
{
    QStringList deduped;
    QSet<QString> seen;
    for(const QString& name : arg_players)
    {
        const QString trimmed = name.trimmed();
        const QString lower = trimmed.toLower();
        if(trimmed.isEmpty() || seen.contains(lower)) continue;
        seen.insert(lower);
        deduped.append(trimmed);
    }

    if(deduped == m_onlinePlayers) return false;
    m_onlinePlayers = deduped;
    return true;
}
