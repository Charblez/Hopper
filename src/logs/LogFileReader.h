//---------------------------------------------------------------------------
// Filename: LogFileReader.h
// Author: Charles Bassani
// Description: Reads the end of plain or gzipped log files and tails
//              newly appended bytes incrementally
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QFile>
#include <QList>
#include <QString>
#include <atomic>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class LogFileReader
{
public:
    //-----------------------------------------------------------------------
    // Struct Definition
    //-----------------------------------------------------------------------
    struct Result
    {
        QString text;
        bool truncated = false;     //Earlier lines were left out
        bool cancelled = false;
        QString error;
    };

    struct AppendResult
    {
        QByteArray bytes;
        QByteArray headFingerprint;
        qint64 fileSize = 0;
        qint64 bytesRead = 0;
        bool reset = false;
        bool unchanged = false;
        bool truncated = false;
        bool cancelled = false;
        QString error;
    };

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr qint64 MAX_INFLATED_BYTES = 256LL * 1024 * 1024;
    static constexpr qint64 HEAD_FINGERPRINT_BYTES = 64;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    LogFileReader() = delete;

    //Last arg_maxBytes of decoded text, starting at a whole line.
    //Files ending in .gz are decompressed in streaming chunks.
    static Result readTail(const QString& arg_path, qint64 arg_maxBytes,
                           std::atomic_bool* argp_cancel = nullptr);

    //Incrementally reads bytes appended after arg_offset for plain logs.
    //Falls back to tail read (reset = true) on shrink, rotation, or big jump.
    static AppendResult readAppended(const QString& arg_path, qint64 arg_offset,
                                     const QByteArray& arg_headFingerprint,
                                     qint64 arg_maxBytes,
                                     std::atomic_bool* argp_cancel = nullptr);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_inflateTail(QFile& arg_file, qint64 arg_maxBytes,
                               QList<QByteArray>& arg_chunks, qint64& arg_totalBytes,
                               bool& arg_truncated, bool& arg_cancelled, QString& arg_error,
                               std::atomic_bool* argp_cancel);
    static QByteArray mf_assembleTail(const QList<QByteArray>& arg_chunks, qint64 arg_totalBytes,
                                      qint64 arg_maxBytes, bool arg_skipPartialFirstLine);
};
