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
    HashingFile(const QString& arg_path, QCryptographicHash::Algorithm arg_algorithm);

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Network retries reopen the device, which restarts the file and the hash
    bool open(OpenMode arg_mode) override;

    QByteArray hexDigest() const;

protected:
    qint64 writeData(const char* arg_data, qint64 arg_length) override;

private:
    //-----------------------------------------------------------------------
    // Variables
    //-----------------------------------------------------------------------
    QCryptographicHash m_hash;
};
