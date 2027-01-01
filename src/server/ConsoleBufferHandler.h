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
    // Constants
    //-----------------------------------------------------------------------
    static constexpr qsizetype MAX_CHARACTERS = 512 * 1024;
    static constexpr qsizetype MIN_SQUEEZE_CAPACITY = 64 * 1024;

    //-----------------------------------------------------------------------
    // Structs
    //-----------------------------------------------------------------------
    struct Delta
    {
        bool reset = false;
        quint64 generation = 0;
        quint64 totalWritten = 0;
        quint64 totalTrimmedLines = 0;
        quint64 trimmedLines = 0;
        QString text;
    };

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    void append(const QByteArray& arg_data, bool arg_stderrStream = false);
    void clear();
    Delta readSince(quint64 arg_generation, quint64 arg_sinceWritten, quint64 arg_sinceTrimmedLines) const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString text() const;
    qsizetype capacity() const;

    void setLimit(int arg_limit);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_trim();
    void mf_squeezeIfNeeded();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    int m_limit = 1000;
    QString m_text;
    quint64 m_generation = 0;
    quint64 m_totalWritten = 0;
    quint64 m_totalTrimmed = 0;
    quint64 m_totalTrimmedLines = 0;
    QStringDecoder m_stdout{QStringDecoder::Utf8};
    QStringDecoder m_stderr{QStringDecoder::Utf8};
};
