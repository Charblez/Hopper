//---------------------------------------------------------------------------
// Filename: ConsoleBufferHandler.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleBufferHandler.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define MAX_CHARACTERS (4 * 1024 * 1024)

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ConsoleBufferHandler::append(const QByteArray& arg_data, bool arg_stderrStream)
{
    m_text += arg_stderrStream ? m_stderr(arg_data) : m_stdout(arg_data);
    mf_trim();
}

void ConsoleBufferHandler::clear()
{
    m_text.clear();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ConsoleBufferHandler::text() const { return m_text; }

void ConsoleBufferHandler::setLimit(int arg_limit)
{
    m_limit = arg_limit;
    mf_trim();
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

    if(position >= 0) m_text.remove(0, position + 1);
    if(m_text.size() > MAX_CHARACTERS) m_text.remove(0, m_text.size() - MAX_CHARACTERS);
}
