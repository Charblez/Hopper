#pragma once
#include <QString>
#include <QStringDecoder>

// Preserve split UTF-8 characters and bound retained output, including long lines.
class ConsoleBufferHandler
{
public:
    void append(const QByteArray& data, bool stderrStream = false)
    {
        m_text += stderrStream ? m_stderr(data) : m_stdout(data);
        trim();
    }
    void setLimit(int limit) { m_limit = limit; trim(); }
    void clear() { m_text.clear(); }
    QString text() const { return m_text; }
private:
    void trim()
    {
        const int end = m_text.endsWith('\n') ? m_text.size() - 1 : m_text.size();
        int position = end;
        for(int i = 0; i < m_limit; ++i)
        {
            if(position <= 0) { position = -1; break; }
            position = m_text.lastIndexOf('\n', position - 1);
            if(position < 0) break;
        }
        if(position >= 0) m_text.remove(0, position + 1);
        constexpr int maxCharacters = 4 * 1024 * 1024;
        if(m_text.size() > maxCharacters) m_text.remove(0, m_text.size() - maxCharacters);
    }
    int m_limit = 1000;
    QString m_text;
    QStringDecoder m_stdout{QStringDecoder::Utf8};
    QStringDecoder m_stderr{QStringDecoder::Utf8};
};
