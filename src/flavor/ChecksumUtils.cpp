//---------------------------------------------------------------------------
// Filename: ChecksumUtils.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ChecksumUtils.h"
//---------------------------------------------------------------------------

#include <QList>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
bool ChecksumUtils::isValidHexDigest(const QByteArray& arg_hex,
                                     QCryptographicHash::Algorithm arg_algorithm)
{
    const int expectedLength = QCryptographicHash::hashLength(arg_algorithm) * 2;
    if(expectedLength <= 0 || arg_hex.size() != expectedLength) return false;

    for(const unsigned char ch : arg_hex)
    {
        const bool isHex = (ch >= '0' && ch <= '9')
                           || (ch >= 'a' && ch <= 'f')
                           || (ch >= 'A' && ch <= 'F');
        if(!isHex) return false;
    }
    return true;
}

bool ChecksumUtils::parseSidecar(const QByteArray& arg_data,
                                 QCryptographicHash::Algorithm arg_algorithm,
                                 QByteArray& arg_hex)
{
    arg_hex.clear();
    for(QByteArray line : arg_data.split('\n'))
    {
        line = line.trimmed();
        if(line.isEmpty()) continue;

        qsizetype end = 0;
        while(end < line.size() && line[end] != ' ' && line[end] != '\t' && line[end] != '\r')
            ++end;
        const QByteArray token = line.left(end);
        if(!isValidHexDigest(token, arg_algorithm)) return false;
        arg_hex = token;
        return true;
    }
    return false;
}
