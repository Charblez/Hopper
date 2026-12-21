//---------------------------------------------------------------------------
// Filename: PlayerCommands.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "PlayerCommands.h"
//---------------------------------------------------------------------------

#include <algorithm>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_REASON_LENGTH 200

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    QString sf_withReason(const QString& arg_command, const QString& arg_reason)
    {
        const QString reason = PlayerCommands::cleanReason(arg_reason);
        return reason.isEmpty() ? arg_command : arg_command + ' ' + reason;
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QString PlayerCommands::cleanReason(const QString& arg_reason)
{
    QString reason = arg_reason;
    std::replace_if(reason.begin(), reason.end(), [](QChar arg_char)
    {
        return arg_char.category() == QChar::Other_Control || arg_char.category() == QChar::Separator_Line
               || arg_char.category() == QChar::Separator_Paragraph;
    }, QChar(' '));
    return reason.simplified().left(MAX_REASON_LENGTH);
}

QString PlayerCommands::op(const QString& arg_name, bool arg_op)
{
    return (arg_op ? "op " : "deop ") + arg_name;
}

QString PlayerCommands::whitelist(const QString& arg_name, bool arg_listed)
{
    return (arg_listed ? "whitelist add " : "whitelist remove ") + arg_name;
}

QString PlayerCommands::ban(const QString& arg_name, const QString& arg_reason)
{
    return sf_withReason("ban " + arg_name, arg_reason);
}

QString PlayerCommands::pardon(const QString& arg_name) { return "pardon " + arg_name; }

QString PlayerCommands::kick(const QString& arg_name, const QString& arg_reason)
{
    return sf_withReason("kick " + arg_name, arg_reason);
}
