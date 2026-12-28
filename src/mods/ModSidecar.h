//---------------------------------------------------------------------------
// Filename: ModSidecar.h
// Author: Charles Bassani
// Description: Hopper's metadata file in a content folder and the file names it
//              is keyed by
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QJsonObject>
#include <QString>

//---------------------------------------------------------------------------
// Namespace Definition
//---------------------------------------------------------------------------
namespace ModSidecar
{
    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    //Maps managed jars to their projects, so updates, conflicts and removal
    //survive restarts and server exports
    constexpr auto FILE_NAME = ".hopper_mods.json";

    //Disabled jars keep their name with this suffix so the server skips them
    constexpr auto DISABLED_SUFFIX = ".disabled";

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //File name with any disabled suffix removed, which is what entries use
    QString baseFileName(const QString& arg_fileName);

    QString path(const QString& arg_contentDir);

    //Every entry by base file name, empty when there is no readable sidecar
    QJsonObject read(const QString& arg_contentDir);
    bool write(const QString& arg_contentDir, const QJsonObject& arg_files);

    //One entry changed in place; an empty folder does nothing
    void setEntry(const QString& arg_contentDir, const QString& arg_baseFileName, const QJsonObject& arg_entry);
    void removeEntry(const QString& arg_contentDir, const QString& arg_baseFileName);
}
