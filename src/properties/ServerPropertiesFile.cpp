//---------------------------------------------------------------------------
// Filename: ServerPropertiesFile.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerPropertiesFile.h"
//---------------------------------------------------------------------------

#include <QFile>
#include <QSaveFile>
#include <QSet>
#include <QStringList>
#include <algorithm>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    //One key/value, which may span several physical lines
    struct LogicalLine
    {
        QStringList physical;
        QString text;
        bool isComment = false;
    };

    bool sf_endsWithContinuation(const QString& arg_line)
    {
        qsizetype slashes = 0;
        for(qsizetype i = arg_line.size() - 1; i >= 0 && arg_line[i] == '\\'; --i) ++slashes;
        return slashes % 2 == 1;
    }

    QList<LogicalLine> sf_logicalLines(const QString& arg_contents)
    {
        QList<LogicalLine> lines;
        QStringList physical = arg_contents.split('\n');
        if(!physical.isEmpty() && physical.last().isEmpty()) physical.removeLast();

        for(qsizetype i = 0; i < physical.size(); ++i)
        {
            LogicalLine line;
            QString current = physical[i];
            if(current.endsWith('\r')) current.chop(1);
            line.physical.append(physical[i]);

            const QString trimmed = current.trimmed();
            if(trimmed.isEmpty() || trimmed.startsWith('#') || trimmed.startsWith('!'))
            {
                line.isComment = true;
                lines.append(line);
                continue;
            }

            line.text = current;
            while(sf_endsWithContinuation(line.text) && i + 1 < physical.size())
            {
                line.text.chop(1);
                QString next = physical[++i];
                line.physical.append(next);
                if(next.endsWith('\r')) next.chop(1);
                line.text += next.trimmed();
            }
            lines.append(line);
        }
        return lines;
    }

    //Key ends at the first unescaped '=', ':' or whitespace
    bool sf_split(const QString& arg_line, QString& arg_key, QString& arg_value)
    {
        qsizetype i = 0;
        while(i < arg_line.size() && arg_line[i].isSpace()) ++i;

        const qsizetype keyStart = i;
        while(i < arg_line.size())
        {
            const QChar c = arg_line[i];
            if(c == '\\') { i += 2; continue; }
            if(c == '=' || c == ':' || c.isSpace()) break;
            ++i;
        }
        const qsizetype keyEnd = std::min(i, arg_line.size());

        while(i < arg_line.size() && arg_line[i].isSpace()) ++i;
        if(i < arg_line.size() && (arg_line[i] == '=' || arg_line[i] == ':')) ++i;
        while(i < arg_line.size() && arg_line[i].isSpace()) ++i;

        arg_key = ServerPropertiesFile::unescape(arg_line.mid(keyStart, keyEnd - keyStart));
        arg_value = ServerPropertiesFile::unescape(arg_line.mid(i));
        return !arg_key.isEmpty();
    }

    bool sf_readContents(const QString& arg_path, QString& arg_contents, QString* argp_error)
    {
        QFile file(arg_path);
        if(!file.open(QIODevice::ReadOnly))
        {
            if(argp_error) *argp_error = file.errorString();
            return false;
        }
        arg_contents = QString::fromUtf8(file.readAll());
        return true;
    }
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
bool ServerPropertiesFile::read(const QString& arg_path, QList<Entry>& arg_entries, QString* argp_error)
{
    arg_entries.clear();
    QString contents;
    if(!sf_readContents(arg_path, contents, argp_error)) return false;

    for(const LogicalLine& line : sf_logicalLines(contents))
    {
        Entry entry;
        if(!line.isComment && sf_split(line.text, entry.key, entry.value)) arg_entries.append(entry);
    }
    return true;
}

QString ServerPropertiesFile::value(const QString& arg_path, const QString& arg_key, const QString& arg_fallback)
{
    QList<Entry> entries;
    if(!read(arg_path, entries)) return arg_fallback;

    for(const Entry& entry : entries)
    {
        if(entry.key == arg_key) return entry.value;
    }
    return arg_fallback;
}

bool ServerPropertiesFile::write(const QString& arg_path, const QMap<QString, QString>& arg_changes,
                                 QString* argp_error)
{
    //A missing file just means every change is appended
    QString contents;
    if(QFile::exists(arg_path) && !sf_readContents(arg_path, contents, argp_error)) return false;

    const QString newline = contents.contains("\r\n") ? "\r\n" : "\n";
    QStringList output;
    QSet<QString> written;

    for(const LogicalLine& line : sf_logicalLines(contents))
    {
        QString key;
        QString value;
        if(!line.isComment && sf_split(line.text, key, value) && arg_changes.contains(key) && !written.contains(key))
        {
            output.append(escape(key, true) + "=" + escape(arg_changes.value(key)));
            written.insert(key);
            continue;
        }

        for(QString physical : line.physical)
        {
            if(physical.endsWith('\r')) physical.chop(1);
            output.append(physical);
        }
    }

    for(auto it = arg_changes.constBegin(); it != arg_changes.constEnd(); ++it)
    {
        if(!written.contains(it.key())) output.append(escape(it.key(), true) + "=" + escape(it.value()));
    }

    QSaveFile file(arg_path);
    if(!file.open(QIODevice::WriteOnly))
    {
        if(argp_error) *argp_error = file.errorString();
        return false;
    }

    file.write((output.join(newline) + newline).toUtf8());
    if(!file.commit())
    {
        if(argp_error) *argp_error = file.errorString();
        return false;
    }
    return true;
}

QString ServerPropertiesFile::unescape(const QString& arg_text)
{
    QString out;
    out.reserve(arg_text.size());
    for(qsizetype i = 0; i < arg_text.size(); ++i)
    {
        const QChar c = arg_text[i];
        if(c != '\\' || i + 1 >= arg_text.size())
        {
            if(c != '\\') out.append(c);
            continue;
        }

        const QChar next = arg_text[++i];
        if(next == 't') out.append('\t');
        else if(next == 'n') out.append('\n');
        else if(next == 'r') out.append('\r');
        else if(next == 'f') out.append('\f');
        else if(next == 'u' && i + 4 < arg_text.size())
        {
            bool ok = false;
            const ushort code = arg_text.mid(i + 1, 4).toUShort(&ok, 16);
            if(ok)
            {
                out.append(QChar(code));
                i += 4;
            }
            else out.append(next);
        }
        else out.append(next);
    }
    return out;
}

QString ServerPropertiesFile::escape(const QString& arg_text, bool arg_isKey)
{
    //Matches java.util.Properties.store, which Minecraft uses
    QString out;
    out.reserve(arg_text.size());
    for(qsizetype i = 0; i < arg_text.size(); ++i)
    {
        const QChar c = arg_text[i];
        switch(c.unicode())
        {
            case ' ': out.append(arg_isKey || i == 0 ? "\\ " : " "); break;
            case '\\': out.append("\\\\"); break;
            case '\t': out.append("\\t"); break;
            case '\n': out.append("\\n"); break;
            case '\r': out.append("\\r"); break;
            case '\f': out.append("\\f"); break;
            case '=':
            case ':':
            case '#':
            case '!': out.append('\\').append(c); break;
            default:
                if(c.unicode() < 0x20 || c.unicode() > 0x7e)
                    out.append("\\u" + QString::number(c.unicode(), 16).rightJustified(4, '0').toUpper());
                else out.append(c);
                break;
        }
    }
    return out;
}
