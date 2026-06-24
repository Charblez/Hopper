//---------------------------------------------------------------------------
// Filename: FileSystemValidator.h
// Author: Charles Bassani
// Description: Validates the apps file system and restores defaults if any
//              data is corrupted or missing
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class FileSystemValidator : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    FileSystemValidator(QObject* argp_parent = nullptr);
    static void validate();
    static void ensureThemeDir();
    static void ensureConfigDir();

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_validateDefaultTheme();
    static bool mf_validateAppConfig();
};

