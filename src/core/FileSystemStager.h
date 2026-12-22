//---------------------------------------------------------------------------
// Filename: FileSystemStager.h
// Author: Charles Bassani
// Description: Validates the apps file system and restores defaults if any
//              data is corrupted or missing
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FileSystemStager
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    static bool stage();

    //Path of a folder in the app's data directory
    static QString directoryPath(const QString& arg_name);

    //Recreates one of the app's folders if it went missing while running
    static bool ensureDirectory(const QString& arg_name);
};
