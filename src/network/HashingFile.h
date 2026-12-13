//---------------------------------------------------------------------------
// Filename: HashingFile.h
// Author: Charles Bassani
// Description: File that hashes everything written to it, so downloads can
//              be verified without re-reading them afterwards
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QCryptographicHash>
#include <QFile>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class HashingFile : public QFile
{
public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    HashingFile(const QString& arg_path, QCryptographicHash::Algorithm arg_algorithm)
        : QFile(arg_path), m_hash(arg_algorithm) {}

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Network retries reopen the device, which restarts the file and the hash
    bool open(OpenMode arg_mode) override
    {
        m_hash.reset();
        return QFile::open(arg_mode);
    }

    QByteArray hexDigest() const { return m_hash.result().toHex(); }

protected:
    qint64 writeData(const char* arg_data, qint64 arg_length) override
    {
        const qint64 written = QFile::writeData(arg_data, arg_length);
        if(written > 0) m_hash.addData(QByteArrayView(arg_data, written));
        return written;
    }

private:
    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QCryptographicHash m_hash;
};
