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
        QList<QByteArray> chunks;
        qint64 totalBytes = 0;
        if(!mf_inflateTail(file, maxBytes, chunks, totalBytes, result.truncated, result.cancelled, result.error, argp_cancel))
            return result;
        bytes = mf_assembleTail(chunks, totalBytes, maxBytes, result.truncated);
    }
    else
    {
        result.truncated = file.size() > maxBytes;
        if(result.truncated) file.seek(file.size() - maxBytes);
        bytes = file.read(maxBytes);
        if(result.truncated)
        {
            const qsizetype newline = bytes.indexOf('\n');
            if(newline >= 0)
            {
                result.text = QString::fromUtf8(bytes.constData() + newline + 1, bytes.size() - newline - 1);
                return result;
            }
        }
    }

    if(argp_cancel && argp_cancel->load(std::memory_order_relaxed))
    {
        result.cancelled = true;
        return result;
    }

    result.text = QString::fromUtf8(bytes);
    return result;
}

LogFileReader::AppendResult LogFileReader::readAppended(const QString& arg_path, qint64 arg_offset,
                                                        const QByteArray& arg_headFingerprint,
                                                        qint64 arg_maxBytes,
                                                        std::atomic_bool* argp_cancel)
{
    AppendResult result;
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

    const qint64 fileSize = file.size();
    result.fileSize = fileSize;

    const qint64 headLen = qMin<qint64>(fileSize, HEAD_FINGERPRINT_BYTES);
    result.headFingerprint = headLen > 0 ? file.read(headLen) : QByteArray();
    const bool headChanged = (arg_offset > 0 && !arg_headFingerprint.isEmpty()
                              && result.headFingerprint != arg_headFingerprint);

    //Exact same size and head means nothing was appended
    if(arg_offset > 0 && !headChanged && fileSize == arg_offset)
    {
        result.unchanged = true;
        return result;
    }

    //First load, shrink, rotation, or jump larger than the tail window falls back to tail read
    const bool needReset = (arg_offset <= 0 || headChanged || fileSize < arg_offset
                            || (fileSize - arg_offset) > maxBytes);
    if(needReset)
    {
        result.reset = true;
        result.truncated = fileSize > maxBytes;
        const qint64 startOffset = result.truncated ? (fileSize - maxBytes) : 0;
        if(!file.seek(startOffset))
        {
            result.error = file.errorString();
            return result;
        }
        result.bytes = file.read(maxBytes);
        result.bytesRead = result.bytes.size();
        if(result.truncated)
        {
            const qsizetype newline = result.bytes.indexOf('\n');
            if(newline >= 0) result.bytes = result.bytes.mid(newline + 1);
        }
    }
    else
    {
        if(!file.seek(arg_offset))
        {
            result.error = file.errorString();
            return result;
        }
        result.bytes = file.read(fileSize - arg_offset);
        result.bytesRead = result.bytes.size();
    }

    if(argp_cancel && argp_cancel->load(std::memory_order_relaxed))
    {
        result.cancelled = true;
        return result;
    }

    return result;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool LogFileReader::mf_inflateTail(QFile& arg_file, qint64 arg_maxBytes,
                                   QList<QByteArray>& arg_chunks, qint64& arg_totalBytes,
                                   bool& arg_truncated, bool& arg_cancelled, QString& arg_error,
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
            //Ring-like chunk queue keeps peak RAM near arg_maxBytes with zero memmoves
            arg_chunks.append(outChunk.left(produced));
            arg_totalBytes += produced;
            while(!arg_chunks.isEmpty() && (arg_totalBytes - arg_chunks.first().size()) >= arg_maxBytes)
            {
                arg_totalBytes -= arg_chunks.first().size();
                arg_chunks.removeFirst();
                arg_truncated = true;
            }
        }

        if(status == Z_OK && eof && stream.avail_in == 0 && produced == 0) break;
    }
    inflateEnd(&stream);

    if(arg_totalBytes > arg_maxBytes) arg_truncated = true;
    return true;
}

QByteArray LogFileReader::mf_assembleTail(const QList<QByteArray>& arg_chunks, qint64 arg_totalBytes,
                                          qint64 arg_maxBytes, bool arg_skipPartialFirstLine)
{
    if(arg_chunks.isEmpty() || arg_totalBytes <= 0) return {};

    qint64 skip = arg_totalBytes > arg_maxBytes ? (arg_totalBytes - arg_maxBytes) : 0;
    QByteArray out;
    out.reserve(static_cast<qsizetype>(arg_totalBytes - skip));

    for(const QByteArray& chunk : arg_chunks)
    {
        if(skip >= chunk.size())
        {
            skip -= chunk.size();
            continue;
        }
        out.append(chunk.constData() + skip, chunk.size() - static_cast<qsizetype>(skip));
        skip = 0;
    }

    if(arg_skipPartialFirstLine)
    {
        const qsizetype newline = out.indexOf('\n');
        if(newline >= 0) return out.mid(newline + 1);
    }
    return out;
}
