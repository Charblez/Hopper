//---------------------------------------------------------------------------
// Filename: ZipArchive.h
// Author: Charles Bassani
// Description: Minimal read-only zip reader on Qt's bundled zlib, for
//              modpack archives (stored and deflated entries, no zip64)
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <atomic>

#include <QFile>
#include <QList>
#include <QString>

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
    // Public Constants
    //-----------------------------------------------------------------------
    static constexpr int DEFAULT_MAX_ENTRY_COUNT = 10000;
    static constexpr qint64 DEFAULT_MAX_ENTRY_BYTES = 256LL * 1024 * 1024;
    static constexpr qint64 DEFAULT_MAX_TOTAL_BYTES = 1024LL * 1024 * 1024;
    static constexpr qint64 DEFAULT_MAX_COMPRESSION_RATIO = 100;
    static constexpr qint64 DEFAULT_MIN_RATIO_CHECK_BYTES = 1024 * 1024;
    static constexpr quint32 DEFAULT_MAX_DIRECTORY_BYTES = 64u * 1024u * 1024u;

    //-----------------------------------------------------------------------
    // Public Types
    //-----------------------------------------------------------------------
    struct Limits
    {
        int maxEntryCount = DEFAULT_MAX_ENTRY_COUNT;
        qint64 maxEntryBytes = DEFAULT_MAX_ENTRY_BYTES;
        qint64 maxTotalBytes = DEFAULT_MAX_TOTAL_BYTES;
        qint64 maxCompressionRatio = DEFAULT_MAX_COMPRESSION_RATIO;
        qint64 minRatioCheckBytes = DEFAULT_MIN_RATIO_CHECK_BYTES;
    };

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
    void setLimits(const Limits& arg_limits);
    const QList<Entry>& entries() const;

    //Reads the central directory; false with a reason when unreadable
    bool open(QString* argp_error);

    //Every entry below arg_destDir; fails on any unsafe path, size limit or bad CRC
    bool extractAll(const QString& arg_destDir,
                    QString* argp_error,
                    const std::atomic_bool* argp_cancel = nullptr);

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
    bool mf_checkLimits(QString* argp_error) const;
    bool mf_readEntry(const Entry& arg_entry,
                      QIODevice* argp_out,
                      QString* argp_error,
                      const std::atomic_bool* argp_cancel);
    static quint32 mf_updateCrc(quint32 arg_crc, const char* arg_data, qint64 arg_size);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QFile m_file;
    QList<Entry> m_entries;
    Limits m_limits;
};
