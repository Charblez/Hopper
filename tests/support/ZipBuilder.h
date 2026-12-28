//---------------------------------------------------------------------------
// Filename: ZipBuilder.h
// Author: Charles Bassani
// Description: Builds zip archives in memory, including deliberately invalid
//              ones no real tool would write
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QList>

//---------------------------------------------------------------------------
// Struct Definition
//---------------------------------------------------------------------------
struct ZipBuilderEntry
{
    QByteArray name;
    QByteArray contents;
    bool deflated = false;

    //Overrides for corrupt entries; negative keeps the correct value
    qint64 crc = -1;
    qint64 uncompressedSize = -1;
    int flags = 0;
    int method = -1;
};

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
QByteArray buildZip(const QList<ZipBuilderEntry>& entries, const QByteArray& comment = {});
