//---------------------------------------------------------------------------
// Filename: ConsoleBufferHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleBufferHandler.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ConsoleBufferHandler::append(const QByteArray& arg_data, bool arg_stderrStream)
{
    if(arg_data.isEmpty()) return;

    const QString decoded = arg_stderrStream ? m_stderr(arg_data) : m_stdout(arg_data);
    if(decoded.isEmpty()) return;

    m_text += decoded;
    m_totalWritten += static_cast<quint64>(decoded.size());
    mf_trim();
}

void ConsoleBufferHandler::clear()
{
    m_text.clear();
    ++m_generation;
    m_totalWritten = 0;
    m_totalTrimmed = 0;
    m_totalTrimmedLines = 0;
    mf_squeezeIfNeeded();
}

ConsoleBufferHandler::Delta ConsoleBufferHandler::readSince(quint64 arg_generation,
                                                            quint64 arg_sinceWritten,
                                                            quint64 arg_sinceTrimmedLines) const
{
    Delta delta;
    delta.generation = m_generation;
    delta.totalWritten = m_totalWritten;
    delta.totalTrimmedLines = m_totalTrimmedLines;

    if(arg_generation != m_generation
       || arg_sinceWritten < m_totalTrimmed
       || arg_sinceWritten > m_totalWritten
       || arg_sinceTrimmedLines > m_totalTrimmedLines)
    {
        delta.reset = true;
        delta.text = m_text;
        return delta;
    }

    delta.trimmedLines = m_totalTrimmedLines - arg_sinceTrimmedLines;
    if(arg_sinceWritten < m_totalWritten)
        delta.text = m_text.mid(static_cast<qsizetype>(arg_sinceWritten - m_totalTrimmed));
    return delta;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ConsoleBufferHandler::text() const { return m_text; }
qsizetype ConsoleBufferHandler::capacity() const { return m_text.capacity(); }

void ConsoleBufferHandler::setLimit(int arg_limit)
{
    if(arg_limit == m_limit) return;
    const bool shrunk = arg_limit < m_limit;
    m_limit = arg_limit;
    if(shrunk) mf_trim();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ConsoleBufferHandler::mf_trim()
{
    //A trailing newline ends the last line rather than starting another
    const qsizetype end = m_text.endsWith('\n') ? m_text.size() - 1 : m_text.size();
    qsizetype position = end;
    for(int i = 0; i < m_limit; ++i)
    {
        if(position <= 0)
        {
            position = -1;
            break;
        }
        position = m_text.lastIndexOf('\n', position - 1);
        if(position < 0) break;
    }

    if(position >= 0)
    {
        const qsizetype removeCount = position + 1;
        const quint64 removedNewlines = static_cast<quint64>(QStringView(m_text).left(removeCount).count('\n'));
        m_text.remove(0, removeCount);
        m_totalTrimmed += static_cast<quint64>(removeCount);
        m_totalTrimmedLines += removedNewlines;
    }

    if(m_text.size() > MAX_CHARACTERS)
    {
        const qsizetype excess = m_text.size() - MAX_CHARACTERS;
        m_text.remove(0, excess);
        //A mid-line cut invalidates incremental line cursors
        ++m_generation;
        m_totalWritten = static_cast<quint64>(m_text.size());
        m_totalTrimmed = 0;
        m_totalTrimmedLines = 0;
    }

    mf_squeezeIfNeeded();
}

void ConsoleBufferHandler::mf_squeezeIfNeeded()
{
    const qsizetype threshold = qMax(MIN_SQUEEZE_CAPACITY, m_text.size() * 2);
    if(m_text.capacity() > threshold) m_text.squeeze();
}
