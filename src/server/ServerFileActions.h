//---------------------------------------------------------------------------
// Filename: ServerFileActions.h
// Author: Charles Bassani
// Description: Changes to the files only a server folder has
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QDir>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
//Failures return false with a message for the user in arg_error
class ServerFileActions
{
public:
    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    ServerFileActions() = delete;

    static bool signEula(const QDir& arg_serverDir, QString& arg_error);

    //Removes the folder named by level-name, which must be inside the server folder
    static bool resetWorld(const QDir& arg_serverDir, QString& arg_error);
};
