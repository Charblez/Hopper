//---------------------------------------------------------------------------
// Filename: HashingFile.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "HashingFile.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
HashingFile::HashingFile(const QString& arg_path, QCryptographicHash::Algorithm arg_algorithm)
    : QFile(arg_path), m_hash(arg_algorithm) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool HashingFile::open(OpenMode arg_mode)
{
    m_hash.reset();
    return QFile::open(arg_mode);
}

QByteArray HashingFile::hexDigest() const { return m_hash.result().toHex(); }

//---------------------------------------------------------------------------
// Protected Functions
//---------------------------------------------------------------------------
qint64 HashingFile::writeData(const char* arg_data, qint64 arg_length)
{
    const qint64 written = QFile::writeData(arg_data, arg_length);
    if(written > 0) m_hash.addData(QByteArrayView(arg_data, written));
    return written;
}
