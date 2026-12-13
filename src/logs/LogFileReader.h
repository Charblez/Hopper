//---------------------------------------------------------------------------
// Filename: LogFileReader.h
// Author: Charles Bassani
// Description: Reads the end of plain or gzipped log files
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>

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
        QString error;
    };

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    LogFileReader() = delete;

    //Last arg_maxBytes of decoded text, starting at a whole line.
    //Files ending in .gz are decompressed.
    static Result readTail(const QString& arg_path, qint64 arg_maxBytes);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    static bool mf_inflateTail(const QByteArray& arg_compressed, qint64 arg_maxBytes,
                               QByteArray& arg_output, bool& arg_truncated, QString& arg_error);
};
