//---------------------------------------------------------------------------
// Filename: ZipArchive.h
// Author: Charles Bassani
// Description: Minimal read-only zip reader on Qt's bundled zlib, for modpacks
//              and loader jars (stored and deflated entries, no zip64)
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFile>
#include <QList>
#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QIODevice;

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ZipArchive
{
public:
    //-----------------------------------------------------------------------
    // Public Types
    //-----------------------------------------------------------------------
    struct Entry
    {
        QString name;
        quint16 flags = 0;
        quint16 method = 0;
        quint32 crc = 0;
        quint32 compressedSize = 0;
        quint32 uncompressedSize = 0;
        quint32 localHeaderOffset = 0;

        bool isDirectory() const { return name.endsWith('/'); }
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ZipArchive(const QString& arg_path);
    ZipArchive(const ZipArchive&) = delete;
    ZipArchive& operator=(const ZipArchive&) = delete;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Reads the central directory; false with a reason when unreadable
    bool open(QString* argp_error);

    //Every entry below arg_destDir; fails on any unsafe path or bad CRC
    bool extractAll(const QString& arg_destDir, QString* argp_error);

    QStringList fileNames() const;
    bool readFile(const QString& arg_name, QByteArray& arg_contents, QString* argp_error);

    //Relative, without "..", drive letters or a leading slash
    static bool isSafeRelativePath(const QString& arg_path);

    //Absolute path of arg_relative inside arg_baseDir, empty when unsafe
    static QString safeJoin(const QString& arg_baseDir, const QString& arg_relative);

private:
    //-----------------------------------------------------------------------
    // Private Constants
    //-----------------------------------------------------------------------
    static constexpr qint64 CHUNK_SIZE = 65536;

    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    bool mf_readEntry(const Entry& arg_entry, QIODevice* argp_out, QString* argp_error);
    static quint32 mf_updateCrc(quint32 arg_crc, const char* arg_data, qint64 arg_size);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QFile m_file;
    QList<Entry> m_entries;
};
