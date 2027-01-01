//---------------------------------------------------------------------------
// Filename: InstanceMetadata.h
// Author: Charles Bassani
// Description: Reads and writes the metadata.json that describes a server or
//              client folder
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class GameInstance;

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace InstanceMetadata
{
    bool save(const GameInstance& arg_instance);

    //Fills argp_instance, folder included, from arg_dir. False when the file
    //is missing or incomplete.
    bool load(const QDir& arg_dir, GameInstance& arg_instance);
}
