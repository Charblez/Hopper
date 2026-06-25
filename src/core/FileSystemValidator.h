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

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static void mf_ensureDir(const QString& arg_dir);
    static bool mf_validateDefaultTheme();
    static bool mf_validateAppConfig();
};

