//---------------------------------------------------------------------------
// Filename: SuggestionRanking.h
// Author: Charles Bassani
// Description: Filters console suggestions by the word being typed and
//              orders the best matches first
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "../console/CommandTree.h"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace SuggestionRanking
{
    //Matching candidates without duplicates, capped to what the popup shows
    QList<CommandTree::Suggestion> rank(const QList<CommandTree::Suggestion>& arg_candidates,
                                        const QString& arg_prefix);
}
