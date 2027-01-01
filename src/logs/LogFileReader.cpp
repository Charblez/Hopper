//---------------------------------------------------------------------------
// Filename: LogFileReader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LogFileReader.h"
//---------------------------------------------------------------------------

#include <QObject>
#include <zlib.h>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define IO_CHUNK 65536
#define GZIP_WINDOW_BITS (16 + MAX_WBITS)

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
LogFileReader::Result LogFileReader::readTail(const QString& arg_path, qint64 arg_maxBytes,
                                              std::atomic_bool* argp_cancel)
{
    Result result;
    if(argp_cancel && argp_cancel->load(std::memory_order_relaxed))
    {
        result.cancelled = true;
        return result;
    }

    const qint64 maxBytes = qMax<qint64>(1, arg_maxBytes);
    QFile file(arg_path);
    if(!file.open(QIODevice::ReadOnly))
    {
        result.error = file.errorString();
        return result;
    }

    QByteArray bytes;
    if(arg_path.endsWith(".gz", Qt::CaseInsensitive))
    {
        if(!mf_inflateTail(file, maxBytes, bytes, result.truncated, result.cancelled, result.error, argp_cancel))
            return result;
    }
    else
    {
        result.truncated = file.size() > maxBytes;
        if(result.truncated) file.seek(file.size() - maxBytes);
        bytes = file.read(maxBytes);
    }

    if(argp_cancel && argp_cancel->load(std::memory_order_relaxed))
    {
        result.cancelled = true;
        return result;
    }

    //Don't start mid-line
    if(result.truncated)
    {
        const qsizetype newline = bytes.indexOf('\n');
        if(newline >= 0) bytes.remove(0, newline + 1);
    }

    result.text = QString::fromUtf8(bytes);
    return result;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool LogFileReader::mf_inflateTail(QFile& arg_file, qint64 arg_maxBytes,
                                   QByteArray& arg_output, bool& arg_truncated,
                                   bool& arg_cancelled, QString& arg_error,
                                   std::atomic_bool* argp_cancel)
{
    z_stream stream = {};
    if(inflateInit2(&stream, GZIP_WINDOW_BITS) != Z_OK)
    {
        arg_error = QObject::tr("Couldn't start decompressing the log.");
        return false;
    }

    QByteArray inChunk(IO_CHUNK, Qt::Uninitialized);
    QByteArray outChunk(IO_CHUNK, Qt::Uninitialized);
    qint64 totalInflated = 0;
    bool eof = false;
    int status = Z_OK;

    while(status != Z_STREAM_END)
    {
        if(argp_cancel && argp_cancel->load(std::memory_order_relaxed))
        {
            inflateEnd(&stream);
            arg_cancelled = true;
            return false;
        }

        if(stream.avail_in == 0 && !eof)
        {
            const qint64 readCount = arg_file.read(inChunk.data(), IO_CHUNK);
            if(readCount < 0)
            {
                inflateEnd(&stream);
                arg_error = arg_file.errorString();
                return false;
            }
            if(readCount == 0) eof = true;
            else
            {
                stream.next_in = reinterpret_cast<Bytef*>(inChunk.data());
                stream.avail_in = static_cast<uInt>(readCount);
            }
        }

        stream.next_out = reinterpret_cast<Bytef*>(outChunk.data());
        stream.avail_out = IO_CHUNK;
        status = inflate(&stream, Z_NO_FLUSH);
        if(status != Z_OK && status != Z_STREAM_END)
        {
            inflateEnd(&stream);
            arg_error = QObject::tr("The log archive is damaged.");
            return false;
        }

        const qsizetype produced = IO_CHUNK - static_cast<qsizetype>(stream.avail_out);
        totalInflated += produced;
        if(totalInflated > MAX_INFLATED_BYTES)
        {
            inflateEnd(&stream);
            arg_error = QObject::tr("The log archive is too large to decompress.");
            return false;
        }

        if(produced > 0)
        {
            arg_output.append(outChunk.constData(), produced);
            //Keep memory bounded on large archives without memmoving every chunk
            if(arg_output.size() > arg_maxBytes * 2)
            {
                arg_output.remove(0, arg_output.size() - arg_maxBytes);
                arg_truncated = true;
            }
        }

        if(status == Z_OK && eof && stream.avail_in == 0 && produced == 0) break;
    }
    inflateEnd(&stream);

    if(arg_output.size() > arg_maxBytes)
    {
        arg_output.remove(0, arg_output.size() - arg_maxBytes);
        arg_truncated = true;
    }
    return true;
}
