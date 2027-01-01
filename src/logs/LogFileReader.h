//---------------------------------------------------------------------------
// Filename: LogFileReader.h
// Author: Charles Bassani
// Description: Reads the end of plain or gzipped log files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QFile>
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

    //-----------------------------------------------------------------------
    // Constants
    //-----------------------------------------------------------------------
    static constexpr qint64 MAX_INFLATED_BYTES = 256LL * 1024 * 1024;

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    LogFileReader() = delete;

    //Last arg_maxBytes of decoded text, starting at a whole line.
    //Files ending in .gz are decompressed in streaming chunks.
    static Result readTail(const QString& arg_path, qint64 arg_maxBytes,
                           std::atomic_bool* argp_cancel = nullptr);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_inflateTail(QFile& arg_file, qint64 arg_maxBytes,
                               QByteArray& arg_output, bool& arg_truncated,
                               bool& arg_cancelled, QString& arg_error,
                               std::atomic_bool* argp_cancel);
};
