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
        QList<qsizetype> lineBytes;
        QByteArray headFingerprint;
        QByteArray newPartialTailBytes;
        qint64 fileSize = 0;
        qint64 bytesRead = 0;
        bool isIncremental = false;
        bool unchanged = false;
        bool truncated = false;
        bool cancelled = false;
        QString error;
    };

    void sf_appendParsed(const QByteArray& arg_bytes, int arg_startLevel, LoadedLog& arg_out)
    {
        const QString text = QString::fromUtf8(arg_bytes);
        arg_out.lines = LogLines::split(text);
        arg_out.lineLevels.reserve(arg_out.lines.size());
        arg_out.lineBytes.reserve(arg_out.lines.size());

        int level = arg_startLevel;
        for(const QString& line : std::as_const(arg_out.lines))
        {
            const int own = ServerLogDocument::levelOf(line);
            if(own != 0) level = own;
            arg_out.lineLevels.append(level);
            arg_out.lineBytes.append(line.toUtf8().size() + 1);
        }
    }

    QByteArray sf_trailingPartial(const QByteArray& arg_combined)
    {
        if(arg_combined.isEmpty() || arg_combined.endsWith('\n')) return {};
        const qsizetype lastNewline = arg_combined.lastIndexOf('\n');
        return lastNewline >= 0 ? arg_combined.mid(lastNewline + 1) : arg_combined;
    }
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ServerLogDocument::ServerLogDocument(QObject* argp_parent)
    : QObject(argp_parent)
{
    //Servers write in bursts; batch them into one incremental read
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
    if(!m_active)
    {
        m_dirty = true;
        return;
    }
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

qint64 ServerLogDocument::lastBytesRead() const { return m_lastBytesRead; }

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QString ServerLogDocument::filePath() const { return m_filePath; }
bool ServerLogDocument::active() const { return m_active; }
int ServerLogDocument::levels() const { return m_levels; }
QString ServerLogDocument::searchText() const { return m_searchText; }
QString ServerLogDocument::text() const { return m_text; }
int ServerLogDocument::totalLines() const { return int(m_lines.size()); }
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
    if(!m_active)
    {
        mf_cancelPending();
        mf_clearState();
        m_dirty = !m_filePath.isEmpty();
        mf_setLoading(false);
        mf_unwatch();
        mf_applyFilter();
        return;
    }
    mf_startLoad(true);
}

void ServerLogDocument::setActive(bool arg_active)
{
    if(arg_active == m_active) return;
    m_active = arg_active;
    emit activeChanged();

    if(!m_active)
    {
        m_reloadTimer.stop();
        mf_unwatch();
        if(m_loading) { mf_cancelPending(); mf_setLoading(false); m_dirty = true; }
        return;
    }

    if(m_filePath.isEmpty()) return;
    if(m_dirty || !m_filePath.endsWith(".gz", Qt::CaseInsensitive))
        mf_startLoad(false);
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
    m_dirty = false;

    if(arg_clearCurrent || m_filePath.isEmpty())
    {
        mf_clearState();
        mf_watch();
        mf_applyFilter();
    }

    if(m_filePath.isEmpty())
    {
        mf_setLoading(false);
        return;
    }

    const QString path = m_filePath;
    const bool isGzip = path.endsWith(".gz", Qt::CaseInsensitive);
    const qint64 offset = isGzip ? 0 : m_fileOffset;
    const QByteArray headFp = isGzip ? QByteArray() : m_headFingerprint;
    const QByteArray prevPartial = isGzip ? QByteArray() : m_partialTailBytes;
    const int baseLevel = (m_lineLevels.isEmpty() || arg_clearCurrent) ? LEVEL_INFO
                          : !prevPartial.isEmpty() ? (m_lineLevels.size() >= 2 ? m_lineLevels[m_lineLevels.size() - 2] : LEVEL_INFO)
                          : m_lineLevels.last();
    const quint64 generation = m_generation;
    auto cancelFlag = std::make_shared<std::atomic_bool>(false);
    m_cancelFlag = cancelFlag;
    auto p_loaded = std::make_shared<LoadedLog>();
    mf_setLoading(true);

    QThread* p_worker = QThread::create([path, isGzip, offset, headFp, prevPartial, baseLevel, cancelFlag, p_loaded]()
    {
        if(isGzip)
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
            sf_appendParsed(result.text.toUtf8(), LEVEL_INFO, *p_loaded);
            return;
        }

        const LogFileReader::AppendResult result =
            LogFileReader::readAppended(path, offset, headFp, LOG_TAIL_BYTES, cancelFlag.get());
        p_loaded->cancelled = result.cancelled;
        p_loaded->error = result.error;
        p_loaded->unchanged = result.unchanged;
        p_loaded->fileSize = result.fileSize;
        p_loaded->bytesRead = result.bytesRead;
        p_loaded->headFingerprint = result.headFingerprint;
        p_loaded->truncated = result.truncated;
        if(result.cancelled || cancelFlag->load(std::memory_order_relaxed))
        {
            p_loaded->cancelled = true;
            return;
        }
        if(result.unchanged || !result.error.isEmpty()) return;

        p_loaded->isIncremental = !result.reset;
        const QByteArray combined = result.reset ? result.bytes : (prevPartial + result.bytes);
        p_loaded->newPartialTailBytes = sf_trailingPartial(combined);
        sf_appendParsed(combined, result.reset ? LEVEL_INFO : baseLevel, *p_loaded);
    });

    //Receiver context `this` guarantees the result slot disconnects if the tab closes mid-read
    QObject::connect(p_worker, &QThread::finished, p_worker, &QObject::deleteLater);
    QObject::connect(p_worker, &QThread::finished, this, [this, generation, p_loaded]()
    {
        if(generation != m_generation || p_loaded->cancelled) return;

        m_cancelFlag.reset();
        m_lastBytesRead = p_loaded->bytesRead;
        mf_setLoading(false);
        mf_watch();

        if(p_loaded->unchanged) return;
        if(!p_loaded->error.isEmpty())
        {
            m_errorText = std::move(p_loaded->error);
            mf_applyFilter();
            return;
        }

        m_errorText.clear();
        m_fileOffset = p_loaded->fileSize;
        m_headFingerprint = std::move(p_loaded->headFingerprint);

        if(p_loaded->isIncremental)
        {
            if(!m_partialTailBytes.isEmpty() && !m_lines.isEmpty())
            {
                m_lines.removeLast();
                m_lineLevels.removeLast();
                m_totalRetainedBytes -= m_lineBytes.takeLast();
            }
            m_lines.append(p_loaded->lines);
            m_lineLevels.append(p_loaded->lineLevels);
            for(const qsizetype bytes : std::as_const(p_loaded->lineBytes))
            {
                m_lineBytes.append(bytes);
                m_totalRetainedBytes += bytes;
            }
            m_partialTailBytes = std::move(p_loaded->newPartialTailBytes);
            mf_trimRetainedBytes();
        }
        else
        {
            m_lines = std::move(p_loaded->lines);
            m_lineLevels = std::move(p_loaded->lineLevels);
            m_lineBytes = std::move(p_loaded->lineBytes);
            m_totalRetainedBytes = 0;
            for(const qsizetype bytes : std::as_const(m_lineBytes)) m_totalRetainedBytes += bytes;
            m_partialTailBytes = std::move(p_loaded->newPartialTailBytes);
            m_truncated = p_loaded->truncated;
        }
        mf_applyFilter();
    });
    p_worker->start();
}

void ServerLogDocument::mf_clearState()
{
    mf_resetTailState();
    m_lines.clear(); m_lineLevels.clear(); m_lineBytes.clear();
    m_totalRetainedBytes = 0; m_truncated = false; m_errorText.clear();
}

void ServerLogDocument::mf_resetTailState()
{
    m_fileOffset = 0;
    m_headFingerprint.clear();
    m_partialTailBytes.clear();
    m_lastBytesRead = 0;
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
    m_shownLines = int(shown.size());
    m_text = shown.join('\n');
    emit textChanged();
}

void ServerLogDocument::mf_watch()
{
    if(!m_active) return;
    //Only the active log grows; archives never change
    const bool shouldWatch = !m_filePath.isEmpty()
                             && !m_filePath.endsWith(".gz", Qt::CaseInsensitive)
                             && QFileInfo::exists(m_filePath);
    const QStringList current = m_watcher.files();
    if(!shouldWatch)
    {
        if(!current.isEmpty()) m_watcher.removePaths(current);
        return;
    }
    if(current.size() == 1 && current.first() == m_filePath) return;
    if(!current.isEmpty()) m_watcher.removePaths(current);
    m_watcher.addPath(m_filePath);
}

void ServerLogDocument::mf_unwatch()
{
    if(!m_watcher.files().isEmpty()) m_watcher.removePaths(m_watcher.files());
}

void ServerLogDocument::mf_trimRetainedBytes()
{
    qsizetype drop = 0;
    while(drop < m_lineBytes.size() && m_totalRetainedBytes > LOG_TAIL_BYTES)
    {
        m_totalRetainedBytes -= m_lineBytes[drop];
        ++drop;
    }
    if(drop > 0)
    {
        m_lines.remove(0, drop);
        m_lineLevels.remove(0, drop);
        m_lineBytes.remove(0, drop);
        m_truncated = true;
    }
}
