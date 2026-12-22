//---------------------------------------------------------------------------
// Filename: ConsoleBufferHandler.h
// Author: Charles Bassani
// Description: Bounded console text for one server
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QString>
#include <QStringDecoder>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
//Keeps UTF-8 characters split across reads intact and bounds the retained
//output, including single long lines
class ConsoleBufferHandler
{
public:
    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void append(const QByteArray& arg_data, bool arg_stderrStream = false);
    void clear();

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString text() const;

    void setLimit(int arg_limit);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_trim();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_limit = 1000;
    QString m_text;
    QStringDecoder m_stdout{QStringDecoder::Utf8};
    QStringDecoder m_stderr{QStringDecoder::Utf8};
};
