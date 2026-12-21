//---------------------------------------------------------------------------
// Filename: FallbackCommands.h
// Author: Charles Bassani
// Description: Built-in command and registry reports in the data
//              generator's format, used offline or while the real ones
//              generate
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace FallbackCommands
{
    QByteArray commandsJson();
    QByteArray registriesJson();
}
