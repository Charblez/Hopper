//---------------------------------------------------------------------------
// Filename: CommandArguments.h
// Author: Charles Bassani
// Description: What each Brigadier argument parser accepts, how to describe
//              it, and which values to suggest for it
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QHash>
#include <QJsonObject>
#include <QStringList>

#include "../console/CommandTree.h"

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct CommandArgumentContext
{
    const QStringList& onlinePlayers;
    const QStringList& offlinePlayers;
    const QHash<QString, QStringList>& registries;
    const QString& prefix;      //Word being typed
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace CommandArguments
{
    //False only when the token can't be a value of the argument
    bool accepts(const QJsonObject& arg_node, const QString& arg_token);

    QString description(const QJsonObject& arg_node, const QString& arg_name);

    QList<CommandTree::Suggestion> candidates(const QString& arg_name,
                                              const QJsonObject& arg_node,
                                              const CommandArgumentContext& arg_context);
}
