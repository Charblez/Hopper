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
    // Types
    //-----------------------------------------------------------------------
    enum class eReadStatus
    {
        OK,
        MISSING,
        UNREADABLE,
        CORRUPT
    };

    struct ReadResult
    {
        eReadStatus status = eReadStatus::OK;
        QJsonObject files;
        QString error;
        QString backupPath;

        bool ok() const { return status == eReadStatus::OK || status == eReadStatus::MISSING; }
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //File name with any disabled suffix removed, which is what entries use
    QString baseFileName(const QString& arg_fileName);

    QString path(const QString& arg_contentDir);

    //Reads the sidecar and distinguishes missing, unreadable and corrupt files.
    //When arg_backupIfCorrupt is true, a corrupt file is copied aside once.
    ReadResult readChecked(const QString& arg_contentDir, bool arg_backupIfCorrupt = false);

    //Every entry by base file name, empty when there is no readable sidecar
    QJsonObject read(const QString& arg_contentDir);

    //Refuses to overwrite an existing unreadable or corrupt sidecar
    bool write(const QString& arg_contentDir, const QJsonObject& arg_files, QString* argp_error = nullptr);

    //One entry changed in place; an empty folder does nothing and returns false
    bool setEntry(const QString& arg_contentDir,
                  const QString& arg_baseFileName,
                  const QJsonObject& arg_entry,
                  QString* argp_error = nullptr);
    bool removeEntry(const QString& arg_contentDir,
                     const QString& arg_baseFileName,
                     QString* argp_error = nullptr);
}
