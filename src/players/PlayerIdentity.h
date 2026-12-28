//---------------------------------------------------------------------------
// Filename: PlayerIdentity.h
// Author: Charles Bassani
// Description: Player ids and names as Minecraft writes them
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace PlayerIdentity
{
    //Lowercase without dashes, or empty when it isn't an id
    QString normalizedUuid(const QString& arg_uuid);

    //The dashed form that Minecraft's files use
    QString dashedUuid(const QString& arg_uuid);

    //Random ids belong to Mojang accounts. Offline-mode and Bedrock ids don't
    //exist there, so nothing can be looked up for them.
    bool isMojangAccount(const QString& arg_uuid);

    //Whether a name is safe to put in a command: no spaces, no selectors
    bool isCommandSafe(const QString& arg_name);
}
