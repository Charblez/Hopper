//---------------------------------------------------------------------------
// Filename: LogFileReader.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LogFileReader.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <zlib.h>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define INFLATE_CHUNK 65536
#define GZIP_WINDOW_BITS (16 + MAX_WBITS)

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
LogFileReader::Result LogFileReader::readTail(const QString& arg_path, qint64 arg_maxBytes)
{
    Result result;
    QFile file(arg_path);
    if(!file.open(QIODevice::ReadOnly))
    {
        result.error = file.errorString();
        return result;
    }

    QByteArray bytes;
    if(arg_path.endsWith(".gz", Qt::CaseInsensitive))
    {
        if(!mf_inflateTail(file.readAll(), arg_maxBytes, bytes, result.truncated, result.error)) return result;
    }
    else
    {
        result.truncated = file.size() > arg_maxBytes;
        if(result.truncated) file.seek(file.size() - arg_maxBytes);
        bytes = file.read(arg_maxBytes);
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
bool LogFileReader::mf_inflateTail(const QByteArray& arg_compressed, qint64 arg_maxBytes,
                                   QByteArray& arg_output, bool& arg_truncated, QString& arg_error)
{
    z_stream stream = {};
    if(inflateInit2(&stream, GZIP_WINDOW_BITS) != Z_OK)
    {
        arg_error = QObject::tr("Couldn't start decompressing the log.");
        return false;
    }

    stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(arg_compressed.constData()));
    stream.avail_in = static_cast<uInt>(arg_compressed.size());

    QByteArray chunk(INFLATE_CHUNK, Qt::Uninitialized);
    int status = Z_OK;
    while(status != Z_STREAM_END)
    {
        stream.next_out = reinterpret_cast<Bytef*>(chunk.data());
        stream.avail_out = INFLATE_CHUNK;
        status = inflate(&stream, Z_NO_FLUSH);
        if(status != Z_OK && status != Z_STREAM_END)
        {
            inflateEnd(&stream);
            arg_error = QObject::tr("The log archive is damaged.");
            return false;
        }

        arg_output.append(chunk.constData(), INFLATE_CHUNK - stream.avail_out);

        //Keep memory bounded on large archives
        if(arg_output.size() > arg_maxBytes * 2)
        {
            arg_output.remove(0, arg_output.size() - arg_maxBytes);
            arg_truncated = true;
        }

        if(status == Z_OK && stream.avail_in == 0 && stream.avail_out != 0) break;
    }
    inflateEnd(&stream);

    if(arg_output.size() > arg_maxBytes)
    {
        arg_output.remove(0, arg_output.size() - arg_maxBytes);
        arg_truncated = true;
    }
    return true;
}
