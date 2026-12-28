//---------------------------------------------------------------------------
// Filename: CommandMetadata.h
// Author: Charles Bassani
// Description: Descriptions, labels and renamed ids that mc's command
//              reports don't carry
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QMap>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace CommandMetadata
{
    //Empty when the command isn't a known vanilla one
    QString commandDescription(const QString& arg_command);
    QString literalDescription(const QString& arg_literal, const QString& arg_fallback = {});
    QString selectorDescription(const QString& arg_selector);

    //Registry a legacy parser draws from; empty for other parsers
    QString parserRegistry(const QString& arg_parser);
    QString registryLabel(const QString& arg_registry, const QString& arg_fallback);
    QStringList popularEntries(const QString& arg_registry);

    //camelCase gamerules and the snake_case names that replaced them
    const QMap<QString, QString>& legacyGamerules();

    //Current name of a legacy gamerule, ignoring case; empty when unknown
    QString modernGamerule(const QString& arg_rule);
}
