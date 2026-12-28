//---------------------------------------------------------------------------
// Filename: SuggestionRanking.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "SuggestionRanking.h"
//---------------------------------------------------------------------------

#include <QSet>
#include <algorithm>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_SUGGESTIONS 50

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //0: starts with prefix (or minecraft:<prefix>), 1: word boundary match,
    //2: contains prefix, -1: no match
    int sf_matchScore(const QString& arg_candidate, const QString& arg_prefix)
    {
        if(arg_prefix.isEmpty()) return 0;

        const QString candidate = arg_candidate.toLower();
        const QString prefix = arg_prefix.toLower();
        if(candidate.startsWith(prefix)) return 0;
        if(!prefix.contains(':') && candidate.startsWith("minecraft:" + prefix)) return 0;

        for(qsizetype i = 1; i < arg_candidate.size(); ++i)
        {
            const QChar previous = arg_candidate[i - 1];
            const bool boundary = previous == '_' || previous == '-' || previous == ':' || previous == '.'
                                  || previous == '/' || (arg_candidate[i].isUpper() && previous.isLower());
            if(boundary && candidate.mid(i).startsWith(prefix)) return 1;
        }

        return candidate.contains(prefix) ? 2 : -1;
    }

    int sf_categoryPriority(const QString& arg_kind)
    {
        if(arg_kind == "player") return 0;
        if(arg_kind == "offline") return 1;
        if(arg_kind == "option" || arg_kind == "subcommand" || arg_kind == "command") return 2;
        if(arg_kind == "selector") return 3;
        if(arg_kind == "registry") return 4;
        return 5;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QList<CommandTree::Suggestion> SuggestionRanking::rank(const QList<CommandTree::Suggestion>& arg_candidates,
                                                        const QString& arg_prefix)
{
    struct Match
    {
        CommandTree::Suggestion item;
        int score;
        int categoryOrder;
    };

    QList<Match> matches;
    QSet<QString> seen;
    for(const CommandTree::Suggestion& candidate : arg_candidates)
    {
        const int score = sf_matchScore(candidate.text, arg_prefix);
        if(score < 0 || seen.contains(candidate.text)) continue;
        seen.insert(candidate.text);
        matches.append({candidate, score, sf_categoryPriority(candidate.kind)});
    }

    if(!arg_prefix.isEmpty())
    {
        std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b)
        {
            if(a.score != b.score) return a.score < b.score;
            if(a.categoryOrder != b.categoryOrder) return a.categoryOrder < b.categoryOrder;
            return a.item.text.compare(b.item.text, Qt::CaseInsensitive) < 0;
        });
    }
    else
    {
        //With empty prefix keep natural order within each category, but always keep
        //online players -> offline players -> options -> selectors -> registries -> snippets
        std::stable_sort(matches.begin(), matches.end(), [](const Match& a, const Match& b)
        {
            return a.categoryOrder < b.categoryOrder;
        });
    }

    QList<CommandTree::Suggestion> ranked;
    for(const Match& match : std::as_const(matches))
    {
        if(ranked.size() == MAX_SUGGESTIONS) break;
        ranked.append(match.item);
    }
    return ranked;
}
