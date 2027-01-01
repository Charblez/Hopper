//---------------------------------------------------------------------------
// Filename: ChecksumUtils.h
// Author: Charles Bassani
// Description: Strict validation and Maven-style sidecar parsing for
//              cryptographic hex digests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QCryptographicHash>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace ChecksumUtils
{
    bool isValidHexDigest(const QByteArray& arg_hex,
                          QCryptographicHash::Algorithm arg_algorithm);

    //Accepts bare "<hex>" or "<hex>  <filename>" on the first non-empty line;
    //fails closed on malformed digests.
    bool parseSidecar(const QByteArray& arg_data,
                      QCryptographicHash::Algorithm arg_algorithm,
                      QByteArray& arg_hex);
}
