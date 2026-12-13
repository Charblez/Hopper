//---------------------------------------------------------------------------
// Filename: ServerLogDocument.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerLogDocument.h"
//---------------------------------------------------------------------------

#include <QFileInfo>

#include "src/logs/LogFileReader.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define LOG_TAIL_BYTES (2 * 1024 * 1024)
#define RELOAD_DELAY_MS 250

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerLogDocument::ServerLogDocument(QObject* argp_parent)
    : QObject(argp_parent)
{
    //Servers write in bursts; batch them into one reload
    m_reloadTimer.setSingleShot(true);
    m_reloadTimer.setInterval(RELOAD_DELAY_MS);
    QObject::connect(&m_reloadTimer, &QTimer::timeout, this, &ServerLogDocument::reload);
    QObject::connect(&m_watcher, &QFileSystemWatcher::fileChanged,
                     &m_reloadTimer, qOverload<>(&QTimer::start));
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ServerLogDocument::reload()
{
    m_lines.clear();
    m_lineLevels.clear();
    m_truncated = false;
    m_errorText.clear();

    if(!m_filePath.isEmpty())
    {
        const LogFileReader::Result result = LogFileReader::readTail(m_filePath, LOG_TAIL_BYTES);
        m_truncated = result.truncated;
        m_errorText = result.error;
        m_lines = result.text.split('\n');
        if(!m_lines.isEmpty() && m_lines.last().isEmpty()) m_lines.removeLast();

        //Stack traces and wrapped output belong to the line above them
        int level = LEVEL_INFO;
        for(QString& line : m_lines)
        {
            if(line.endsWith('\r')) line.chop(1);
            const int own = levelOf(line);
            if(own != 0) level = own;
            m_lineLevels.append(level);
        }
    }

    mf_watch();
    mf_applyFilter();
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
int ServerLogDocument::levelOf(const QString& arg_line)
{
    //"[12:00:00] [Server thread/WARN]: ..." and "[12:00:00 WARN]: ..."
    if(!arg_line.startsWith('[')) return 0;
    const QString head = arg_line.left(arg_line.indexOf("]:") + 1);
    if(head.isEmpty()) return 0;

    if(head.contains("ERROR]") || head.contains("FATAL]")) return LEVEL_ERROR;
    if(head.contains("WARN]")) return LEVEL_WARN;
    if(head.contains("INFO]") || head.contains("DEBUG]")) return LEVEL_INFO;
    return 0;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ServerLogDocument::filePath() const { return m_filePath; }
int ServerLogDocument::levels() const { return m_levels; }
QString ServerLogDocument::searchText() const { return m_searchText; }
QString ServerLogDocument::text() const { return m_text; }
int ServerLogDocument::totalLines() const { return m_lines.size(); }
int ServerLogDocument::shownLines() const { return m_shownLines; }
bool ServerLogDocument::truncated() const { return m_truncated; }
QString ServerLogDocument::errorText() const { return m_errorText; }

void ServerLogDocument::setFilePath(const QString& arg_path)
{
    if(arg_path == m_filePath) return;
    m_filePath = arg_path;
    emit filePathChanged();
    reload();
}

void ServerLogDocument::setLevels(int arg_levels)
{
    if(arg_levels == m_levels) return;
    m_levels = arg_levels;
    emit levelsChanged();
    mf_applyFilter();
}

void ServerLogDocument::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;
    m_searchText = arg_text;
    emit searchTextChanged();
    mf_applyFilter();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ServerLogDocument::mf_applyFilter()
{
    QStringList shown;
    for(qsizetype i = 0; i < m_lines.size(); ++i)
    {
        if(!(m_lineLevels[i] & m_levels)) continue;
        if(!m_searchText.isEmpty() && !m_lines[i].contains(m_searchText, Qt::CaseInsensitive)) continue;
        shown.append(m_lines[i]);
    }

    m_shownLines = shown.size();
    m_text = shown.join('\n');
    emit textChanged();
}

void ServerLogDocument::mf_watch()
{
    //Only the active log grows; archives never change
    if(!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if(!m_filePath.isEmpty() && !m_filePath.endsWith(".gz") && QFileInfo::exists(m_filePath))
        m_watcher.addPath(m_filePath);
}
