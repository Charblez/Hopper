//---------------------------------------------------------------------------
// Filename: PlayerCommands.h
// Author: Charles Bassani
// Description: Console commands that manage players
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Names must pass PlayerIdentity::isCommandSafe
namespace PlayerCommands
{
    //One line without control characters, so it can't carry a second command
    QString cleanReason(const QString& arg_reason);

    QString op(const QString& arg_name, bool arg_op);
    QString whitelist(const QString& arg_name, bool arg_listed);
    QString ban(const QString& arg_name, const QString& arg_reason);
    QString pardon(const QString& arg_name);
    QString kick(const QString& arg_name, const QString& arg_reason);
}
