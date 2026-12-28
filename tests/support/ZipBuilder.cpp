//---------------------------------------------------------------------------
// Filename: ZipBuilder.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ZipBuilder.h"
//---------------------------------------------------------------------------

#include <QtEndian>

#include "TestFiles.h"

//---------------------------------------------------------------------------
// Helpers
//---------------------------------------------------------------------------
namespace
{
    constexpr qsizetype GZIP_HEADER_SIZE = 10;
    constexpr qsizetype GZIP_TRAILER_SIZE = 8;

    void append16(QByteArray& out, quint32 value)
    {
        const quint16 little = qToLittleEndian(quint16(value));
        out.append(reinterpret_cast<const char*>(&little), sizeof(little));
    }

    void append32(QByteArray& out, quint32 value)
    {
        const quint32 little = qToLittleEndian(value);
        out.append(reinterpret_cast<const char*>(&little), sizeof(little));
    }
}

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QByteArray buildZip(const QList<ZipBuilderEntry>& entries, const QByteArray& comment)
{
    QByteArray archive;
    QByteArray directory;
    for(const ZipBuilderEntry& entry : entries)
    {
        //A gzip stream holds the raw deflate data and CRC-32 a zip entry needs
        const QByteArray compressed = gzip(entry.contents);
        const QByteArray trailer = compressed.last(GZIP_TRAILER_SIZE);
        const QByteArray data = entry.deflated
            ? compressed.sliced(GZIP_HEADER_SIZE, compressed.size() - GZIP_HEADER_SIZE - GZIP_TRAILER_SIZE)
            : entry.contents;

        //Fields shared by the local and central headers
        QByteArray fields;
        append16(fields, 20); //Version needed
        append16(fields, entry.flags);
        append16(fields, entry.method >= 0 ? entry.method : (entry.deflated ? 8 : 0));
        append32(fields, 0); //Modification time and date
        append32(fields, entry.crc >= 0 ? quint32(entry.crc) : qFromLittleEndian<quint32>(trailer.constData()));
        append32(fields, quint32(data.size()));
        append32(fields, quint32(entry.uncompressedSize >= 0 ? entry.uncompressedSize : entry.contents.size()));
        append16(fields, quint32(entry.name.size()));
        append16(fields, 0); //Extra field length

        append32(directory, 0x02014b50);
        append16(directory, 20); //Version made by
        directory += fields;
        directory += QByteArray(10, '\0'); //Comment length, disk, attributes
        append32(directory, quint32(archive.size()));
        directory += entry.name;

        append32(archive, 0x04034b50);
        archive += fields + entry.name + data;
    }

    const qsizetype directoryOffset = archive.size();
    archive += directory;
    append32(archive, 0x06054b50);
    append32(archive, 0); //Disk numbers
    append16(archive, quint32(entries.size()));
    append16(archive, quint32(entries.size()));
    append32(archive, quint32(directory.size()));
    append32(archive, quint32(directoryOffset));
    append16(archive, quint32(comment.size()));
    archive += comment;
    return archive;
}
