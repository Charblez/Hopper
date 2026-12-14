//---------------------------------------------------------------------------
// Filename: ConsoleDocument.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleDocument.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QGuiApplication>

#include "src/logs/ServerLogDocument.h"
#include "src/server/ServerManager.h"
#include "src/server/ServerPlayerTracker.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ConsoleDocument::ConsoleDocument(QObject* argp_parent)
    : QObject(argp_parent)
{
    QObject::connect(&ServerManager::instance(), &ServerManager::consoleChanged,
                     this, [this](const QString& arg_id)
    {
        if(mp_server && arg_id == mp_server->id()) refresh();
    });
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ConsoleDocument::refresh()
{
    setSourceText(mp_server ? ServerManager::instance().consoleText(mp_server->id()) : QString());
}

void ConsoleDocument::clear()
{
    if(mp_server) ServerManager::instance().clearConsole(mp_server->id());
    else setSourceText({});
}

bool ConsoleDocument::copyToClipboard() const
{
    if(m_text.isEmpty() || !QGuiApplication::clipboard()) return false;
    QGuiApplication::clipboard()->setText(m_text);
    return true;
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ConsoleDocument::setSourceText(const QString& arg_rawText)
{
    m_lines.clear();
    m_lineLevels.clear();
    m_warnCount = 0;
    m_errorCount = 0;

    if(!arg_rawText.isEmpty())
    {
        const QString clean = ServerPlayerTracker::stripFormatting(arg_rawText);
        m_lines = clean.split('\n');
        if(!m_lines.isEmpty() && m_lines.last().isEmpty()) m_lines.removeLast();

        int activeLevel = LEVEL_INFO;
        for(QString& line : m_lines)
        {
            if(line.endsWith('\r')) line.chop(1);

            if(line.startsWith(QStringLiteral("> ")))
            {
                activeLevel = LEVEL_INFO;
                m_lineLevels.append(activeLevel);
                continue;
            }

            const int own = ServerLogDocument::levelOf(line);
            if(own != 0)
            {
                activeLevel = own;
                if(own == LEVEL_WARN) ++m_warnCount;
                else if(own == LEVEL_ERROR) ++m_errorCount;
            }
            m_lineLevels.append(activeLevel);
        }
    }

    mf_applyFilter();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ConsoleDocument::server() const { return mp_server; }
int ConsoleDocument::levels() const { return m_levels; }
QString ConsoleDocument::searchText() const { return m_searchText; }
QString ConsoleDocument::text() const { return m_text; }
int ConsoleDocument::totalLines() const { return m_lines.size(); }
int ConsoleDocument::shownLines() const { return m_shownLines; }
int ConsoleDocument::warnCount() const { return m_warnCount; }
int ConsoleDocument::errorCount() const { return m_errorCount; }
int ConsoleDocument::matchCount() const { return m_matchCount; }

void ConsoleDocument::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;
    mp_server = argp_server;
    emit serverChanged();
    refresh();
}

void ConsoleDocument::setLevels(int arg_levels)
{
    if(arg_levels == m_levels) return;
    m_levels = arg_levels;
    emit levelsChanged();
    mf_applyFilter();
}

void ConsoleDocument::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;
    m_searchText = arg_text;
    emit searchTextChanged();
    mf_applyFilter();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ConsoleDocument::mf_applyFilter()
{
    QStringList shown;
    shown.reserve(m_lines.size());
    m_matchCount = 0;

    for(qsizetype i = 0; i < m_lines.size(); ++i)
    {
        if(!(m_lineLevels[i] & m_levels)) continue;
        if(!m_searchText.isEmpty())
        {
            if(!m_lines[i].contains(m_searchText, Qt::CaseInsensitive)) continue;
            ++m_matchCount;
        }
        shown.append(m_lines[i]);
    }

    m_shownLines = shown.size();
    m_text = shown.join('\n');
    emit textChanged();
}
