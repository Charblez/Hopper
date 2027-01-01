//---------------------------------------------------------------------------
// Filename: ServerLogDocument.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ServerLogDocument.h"
//---------------------------------------------------------------------------

#include <QFileInfo>
#include <QThread>
#include <utility>

#include "src/logs/LogFileReader.h"
#include "src/logs/LogLines.h"

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define LOG_TAIL_BYTES (2 * 1024 * 1024)
#define RELOAD_DELAY_MS 250

//---------------------------------------------------------------------------
// Internal Structs
//---------------------------------------------------------------------------
namespace
{
    struct LoadedLog
    {
        QStringList lines;
        QList<int> lineLevels;
        bool truncated = false;
        bool cancelled = false;
        QString error;
    };
}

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

ServerLogDocument::~ServerLogDocument()
{
    m_reloadTimer.stop();
    mf_cancelPending();
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ServerLogDocument::reload()
{
    mf_startLoad(false);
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
bool ServerLogDocument::loading() const { return m_loading; }

void ServerLogDocument::setFilePath(const QString& arg_path)
{
    if(arg_path == m_filePath) return;
    m_reloadTimer.stop();
    m_filePath = arg_path;
    emit filePathChanged();
    mf_startLoad(true);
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
void ServerLogDocument::mf_startLoad(bool arg_clearCurrent)
{
    mf_cancelPending();

    if(arg_clearCurrent || m_filePath.isEmpty())
    {
        m_lines.clear();
        m_lineLevels.clear();
        m_truncated = false;
        m_errorText.clear();
        mf_watch();
        mf_applyFilter();
    }

    if(m_filePath.isEmpty())
    {
        mf_setLoading(false);
        return;
    }

    const QString path = m_filePath;
    const quint64 generation = m_generation;
    auto cancelFlag = std::make_shared<std::atomic_bool>(false);
    m_cancelFlag = cancelFlag;
    auto p_loaded = std::make_shared<LoadedLog>();
    mf_setLoading(true);

    QThread* p_worker = QThread::create([path, cancelFlag, p_loaded]()
    {
        const LogFileReader::Result result = LogFileReader::readTail(path, LOG_TAIL_BYTES, cancelFlag.get());
        p_loaded->truncated = result.truncated;
        p_loaded->cancelled = result.cancelled;
        p_loaded->error = result.error;
        if(result.cancelled || cancelFlag->load(std::memory_order_relaxed))
        {
            p_loaded->cancelled = true;
            return;
        }

        p_loaded->lines = LogLines::split(result.text);
        p_loaded->lineLevels.reserve(p_loaded->lines.size());
        //Stack traces and wrapped output belong to the line above them
        int level = LEVEL_INFO;
        for(const QString& line : std::as_const(p_loaded->lines))
        {
            const int own = ServerLogDocument::levelOf(line);
            if(own != 0) level = own;
            p_loaded->lineLevels.append(level);
        }
    });

    //Receiver context `this` guarantees the result slot disconnects if the tab closes mid-read
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, p_loaded]()
    {
        if(generation != m_generation || p_loaded->cancelled) return;

        m_cancelFlag.reset();
        m_lines = std::move(p_loaded->lines);
        m_lineLevels = std::move(p_loaded->lineLevels);
        m_truncated = p_loaded->truncated;
        m_errorText = std::move(p_loaded->error);
        mf_setLoading(false);
        mf_watch();
        mf_applyFilter();
    });
    p_worker->start();
}

void ServerLogDocument::mf_cancelPending()
{
    ++m_generation;
    if(m_cancelFlag)
    {
        m_cancelFlag->store(true, std::memory_order_relaxed);
        m_cancelFlag.reset();
    }
}

void ServerLogDocument::mf_setLoading(bool arg_loading)
{
    if(arg_loading == m_loading) return;
    m_loading = arg_loading;
    emit loadingChanged();
}

void ServerLogDocument::mf_applyFilter()
{
    const QStringList shown = LogLines::filter(m_lines, m_lineLevels, m_levels, m_searchText);
    m_shownLines = shown.size();
    m_text = shown.join('\n');
    emit textChanged();
}

void ServerLogDocument::mf_watch()
{
    //Only the active log grows; archives never change
    if(!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
    if(!m_filePath.isEmpty() && !m_filePath.endsWith(".gz", Qt::CaseInsensitive) && QFileInfo::exists(m_filePath))
        m_watcher.addPath(m_filePath);
}
