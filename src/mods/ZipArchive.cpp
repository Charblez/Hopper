//---------------------------------------------------------------------------
// Filename: ZipArchive.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ZipArchive.h"
//---------------------------------------------------------------------------

#include <array>
#include <utility>

#include <QDir>
#include <QFileInfo>
#include <QStorageInfo>
#include <QtEndian>
#include <zlib.h>

#include "../core/Logging.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define ZIP_LOCAL_HEADER_SIGNATURE 0x04034b50u
#define ZIP_CENTRAL_HEADER_SIGNATURE 0x02014b50u
#define ZIP_END_SIGNATURE 0x06054b50u
#define ZIP_END_RECORD_SIZE 22
#define ZIP_MAX_COMMENT 65535
#define ZIP_FLAG_ENCRYPTED 0x0001
#define ZIP_METHOD_STORED 0
#define ZIP_METHOD_DEFLATED 8

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    quint16 mf_le16(const QByteArray& arg_data, qint64 arg_offset)
    {
        return qFromLittleEndian<quint16>(reinterpret_cast<const uchar*>(arg_data.constData() + arg_offset));
    }

    quint32 mf_le32(const QByteArray& arg_data, qint64 arg_offset)
    {
        return qFromLittleEndian<quint32>(reinterpret_cast<const uchar*>(arg_data.constData() + arg_offset));
    }

    bool mf_fail(QString* argp_error, const QString& arg_message)
    {
        if(argp_error) *argp_error = arg_message;
        return false;
    }

    bool mf_cancelled(const std::atomic_bool* argp_cancel, QString* argp_error)
    {
        if(!argp_cancel || !argp_cancel->load(std::memory_order_relaxed)) return false;
        if(argp_error) *argp_error = QObject::tr("Cancelled");
        return true;
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ZipArchive::ZipArchive(const QString& arg_path)
    : m_file(arg_path) {}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
void ZipArchive::setLimits(const Limits& arg_limits) { m_limits = arg_limits; }
const QList<ZipArchive::Entry>& ZipArchive::entries() const { return m_entries; }
bool ZipArchive::open(QString* argp_error)
{
    m_entries.clear();
    if(!m_file.isOpen() && !m_file.open(QIODevice::ReadOnly))
        return mf_fail(argp_error, QObject::tr("Couldn't open the archive"));

    //The end record sits in the last 22 bytes plus an optional comment
    const qint64 fileSize = m_file.size();
    if(fileSize < ZIP_END_RECORD_SIZE) return mf_fail(argp_error, QObject::tr("The archive is damaged"));

    const qint64 tailSize = qMin<qint64>(fileSize, ZIP_END_RECORD_SIZE + ZIP_MAX_COMMENT);
    if(!m_file.seek(fileSize - tailSize)) return mf_fail(argp_error, QObject::tr("The archive is damaged"));
    const QByteArray tail = m_file.read(tailSize);
    if(tail.size() != tailSize) return mf_fail(argp_error, QObject::tr("The archive is damaged"));

    qint64 endOffset = -1;
    for(qint64 i = tail.size() - ZIP_END_RECORD_SIZE; i >= 0; --i)
    {
        if(mf_le32(tail, i) == ZIP_END_SIGNATURE)
        {
            endOffset = i;
            break;
        }
    }
    if(endOffset < 0) return mf_fail(argp_error, QObject::tr("Not a zip archive"));

    const quint16 entryCount = mf_le16(tail, endOffset + 10);
    const quint32 directorySize = mf_le32(tail, endOffset + 12);
    const quint32 directoryOffset = mf_le32(tail, endOffset + 16);
    if(entryCount == 0xFFFF || directoryOffset == 0xFFFFFFFFu)
        return mf_fail(argp_error, QObject::tr("Zip64 archives aren't supported"));
    if(entryCount > m_limits.maxEntryCount)
        return mf_fail(argp_error, QObject::tr("The archive contains too many entries"));
    if(directorySize > DEFAULT_MAX_DIRECTORY_BYTES)
        return mf_fail(argp_error, QObject::tr("The archive directory is too large"));
    if(static_cast<qint64>(directoryOffset) + directorySize > fileSize)
        return mf_fail(argp_error, QObject::tr("The archive is damaged"));

    if(!m_file.seek(directoryOffset)) return mf_fail(argp_error, QObject::tr("The archive is damaged"));
    const QByteArray directory = m_file.read(directorySize);
    if(directory.size() != static_cast<qint64>(directorySize))
        return mf_fail(argp_error, QObject::tr("The archive is damaged"));

    qint64 cursor = 0;
    for(int i = 0; i < entryCount; ++i)
    {
        if(cursor + 46 > directory.size() || mf_le32(directory, cursor) != ZIP_CENTRAL_HEADER_SIGNATURE)
            return mf_fail(argp_error, QObject::tr("The archive is damaged"));

        Entry entry;
        entry.flags = mf_le16(directory, cursor + 8);
        entry.method = mf_le16(directory, cursor + 10);
        entry.crc = mf_le32(directory, cursor + 16);
        entry.compressedSize = mf_le32(directory, cursor + 20);
        entry.uncompressedSize = mf_le32(directory, cursor + 24);
        const quint16 nameLength = mf_le16(directory, cursor + 28);
        const quint16 extraLength = mf_le16(directory, cursor + 30);
        const quint16 commentLength = mf_le16(directory, cursor + 32);
        entry.localHeaderOffset = mf_le32(directory, cursor + 42);

        if(cursor + 46 + nameLength > directory.size())
            return mf_fail(argp_error, QObject::tr("The archive is damaged"));

        //Pack tools write UTF-8; ASCII names read the same either way
        entry.name = QString::fromUtf8(directory.mid(cursor + 46, nameLength));
        if(entry.name.contains(QChar('\0')))
            return mf_fail(argp_error, QObject::tr("The archive contains an unsafe path"));
        entry.name.replace('\\', '/');
        m_entries.append(entry);

        cursor += 46 + nameLength + extraLength + commentLength;
    }

    return true;
}

bool ZipArchive::extractAll(const QString& arg_destDir,
                            QString* argp_error,
                            const std::atomic_bool* argp_cancel)
{
    if(mf_cancelled(argp_cancel, argp_error)) return false;
    if(!QDir().mkpath(arg_destDir)) return mf_fail(argp_error, QObject::tr("Couldn't create %1").arg(arg_destDir));
    if(!mf_checkLimits(argp_error)) return false;

    qint64 totalSize = 0;
    for(const Entry& entry : std::as_const(m_entries)) totalSize += entry.uncompressedSize;
    const qint64 available = QStorageInfo(arg_destDir).bytesAvailable();
    if(available >= 0 && totalSize > available)
        return mf_fail(argp_error, QObject::tr("Not enough disk space to extract the archive"));

    for(const Entry& entry : std::as_const(m_entries))
    {
        if(mf_cancelled(argp_cancel, argp_error)) return false;
        const QString target = safeJoin(arg_destDir, entry.name);
        if(target.isEmpty())
            return mf_fail(argp_error, QObject::tr("The archive contains an unsafe path: %1").arg(entry.name));

        if(entry.isDirectory())
        {
            if(!QDir().mkpath(target)) return mf_fail(argp_error, QObject::tr("Couldn't create %1").arg(target));
            continue;
        }

        if(!QDir().mkpath(QFileInfo(target).absolutePath()))
            return mf_fail(argp_error, QObject::tr("Couldn't create the folder for %1").arg(entry.name));

        QFile out(target);
        if(!out.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return mf_fail(argp_error, QObject::tr("Couldn't write %1").arg(entry.name));

        if(!mf_readEntry(entry, &out, argp_error, argp_cancel))
        {
            out.close();
            out.remove();
            return false;
        }

        //The last buffered bytes can still fail, for example on a full drive
        if(!out.flush()) return mf_fail(argp_error, QObject::tr("Couldn't write %1").arg(entry.name));
        out.close();
    }

    return true;
}

bool ZipArchive::isSafeRelativePath(const QString& arg_path)
{
    if(arg_path.contains(QChar('\0'))) return false;
    QString path = arg_path;
    path.replace('\\', '/');

    if(path.trimmed().isEmpty() || path.startsWith('/') || path.contains(':')) return false;

    const QStringList segments = path.split('/', Qt::SkipEmptyParts);
    for(const QString& segment : segments)
    {
        if(segment == "..") return false;
    }
    return !segments.isEmpty();
}

QString ZipArchive::safeJoin(const QString& arg_baseDir, const QString& arg_relative)
{
    if(!isSafeRelativePath(arg_relative)) return {};

    QString relative = arg_relative;
    relative.replace('\\', '/');

    const QString base = QDir::cleanPath(QDir(arg_baseDir).absolutePath());
    const QString joined = QDir::cleanPath(base + '/' + relative);
    if(!joined.startsWith(base + '/')) return {};
    return joined;
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
bool ZipArchive::mf_checkLimits(QString* argp_error) const
{
    if(m_entries.size() > m_limits.maxEntryCount)
        return mf_fail(argp_error, QObject::tr("The archive contains too many entries"));

    qint64 totalSize = 0;
    for(const Entry& entry : std::as_const(m_entries))
    {
        const qint64 entrySize = static_cast<qint64>(entry.uncompressedSize);
        if(entrySize > m_limits.maxEntryBytes)
            return mf_fail(argp_error, QObject::tr("%1 exceeds the maximum extraction size").arg(entry.name));
        if(entry.method == ZIP_METHOD_DEFLATED && entrySize >= m_limits.minRatioCheckBytes
           && (entry.compressedSize == 0
               || entrySize / static_cast<qint64>(entry.compressedSize) > m_limits.maxCompressionRatio))
            return mf_fail(argp_error, QObject::tr("%1 exceeds the safe compression ratio").arg(entry.name));
        if(entrySize > m_limits.maxTotalBytes - totalSize)
            return mf_fail(argp_error, QObject::tr("The archive exceeds the maximum extraction size"));
        totalSize += entrySize;
    }
    return true;
}

bool ZipArchive::mf_readEntry(const Entry& arg_entry,
                              QIODevice* argp_out,
                              QString* argp_error,
                              const std::atomic_bool* argp_cancel)
{
    const QString damaged = QObject::tr("%1 is damaged").arg(arg_entry.name);

    if(arg_entry.flags & ZIP_FLAG_ENCRYPTED)
        return mf_fail(argp_error, QObject::tr("%1 is encrypted").arg(arg_entry.name));
    if(arg_entry.method != ZIP_METHOD_STORED && arg_entry.method != ZIP_METHOD_DEFLATED)
        return mf_fail(argp_error, QObject::tr("%1 uses an unsupported compression").arg(arg_entry.name));

    //The local header repeats the name and may carry a different extra field
    if(!m_file.seek(arg_entry.localHeaderOffset)) return mf_fail(argp_error, damaged);
    const QByteArray header = m_file.read(30);
    if(header.size() != 30 || mf_le32(header, 0) != ZIP_LOCAL_HEADER_SIGNATURE) return mf_fail(argp_error, damaged);

    const qint64 dataOffset = static_cast<qint64>(arg_entry.localHeaderOffset) + 30
                              + mf_le16(header, 26) + mf_le16(header, 28);
    if(dataOffset < 0 || dataOffset > m_file.size()
       || static_cast<qint64>(arg_entry.compressedSize) > m_file.size() - dataOffset
       || !m_file.seek(dataOffset))
        return mf_fail(argp_error, damaged);

    qint64 remaining = arg_entry.compressedSize;
    qint64 produced = 0;
    quint32 crc = 0;

    if(arg_entry.method == ZIP_METHOD_STORED)
    {
        if(arg_entry.compressedSize != arg_entry.uncompressedSize) return mf_fail(argp_error, damaged);

        while(remaining > 0)
        {
            if(mf_cancelled(argp_cancel, argp_error)) return false;
            const QByteArray chunk = m_file.read(qMin(remaining, CHUNK_SIZE));
            if(chunk.isEmpty()) return mf_fail(argp_error, damaged);
            if(argp_out->write(chunk) != chunk.size())
                return mf_fail(argp_error, QObject::tr("Couldn't write %1").arg(arg_entry.name));

            crc = mf_updateCrc(crc, chunk.constData(), chunk.size());
            remaining -= chunk.size();
            produced += chunk.size();
        }
    }
    else
    {
        z_stream stream = {};
        if(inflateInit2(&stream, -MAX_WBITS) != Z_OK) return mf_fail(argp_error, damaged);

        QByteArray input;
        QByteArray output(CHUNK_SIZE, Qt::Uninitialized);
        int status = Z_OK;
        while(status != Z_STREAM_END)
        {
            if(mf_cancelled(argp_cancel, argp_error))
            {
                inflateEnd(&stream);
                return false;
            }
            if(stream.avail_in == 0 && remaining > 0)
            {
                input = m_file.read(qMin(remaining, CHUNK_SIZE));
                if(input.isEmpty())
                {
                    inflateEnd(&stream);
                    return mf_fail(argp_error, damaged);
                }
                remaining -= input.size();
                stream.next_in = reinterpret_cast<Bytef*>(input.data());
                stream.avail_in = static_cast<uInt>(input.size());
            }

            stream.next_out = reinterpret_cast<Bytef*>(output.data());
            stream.avail_out = static_cast<uInt>(CHUNK_SIZE);
            status = inflate(&stream, Z_NO_FLUSH);
            if(status != Z_OK && status != Z_STREAM_END)
            {
                inflateEnd(&stream);
                return mf_fail(argp_error, damaged);
            }

            const qint64 written = CHUNK_SIZE - stream.avail_out;
            produced += written;

            //Declared sizes bound the output, so a crafted entry can't balloon
            if(produced > static_cast<qint64>(arg_entry.uncompressedSize)
               || argp_out->write(output.constData(), written) != written)
            {
                inflateEnd(&stream);
                return mf_fail(argp_error, damaged);
            }
            crc = mf_updateCrc(crc, output.constData(), written);
        }
        inflateEnd(&stream);
    }

    if(produced != static_cast<qint64>(arg_entry.uncompressedSize) || crc != arg_entry.crc)
        return mf_fail(argp_error, damaged);

    return true;
}

quint32 ZipArchive::mf_updateCrc(quint32 arg_crc, const char* arg_data, qint64 arg_size)
{
    //Standard CRC-32 (zip), table built once
    static const std::array<quint32, 256> table = []()
    {
        std::array<quint32, 256> result{};
        for(quint32 i = 0; i < 256; ++i)
        {
            quint32 value = i;
            for(int bit = 0; bit < 8; ++bit) value = (value & 1u) ? (0xEDB88320u ^ (value >> 1)) : (value >> 1);
            result[i] = value;
        }
        return result;
    }();

    quint32 crc = ~arg_crc;
    for(qint64 i = 0; i < arg_size; ++i)
        crc = table[(crc ^ static_cast<uchar>(arg_data[i])) & 0xFFu] ^ (crc >> 8);
    return ~crc;
}
