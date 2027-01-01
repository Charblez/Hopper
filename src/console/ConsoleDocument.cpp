//---------------------------------------------------------------------------
// Filename: ConsoleDocument.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleDocument.h"
//---------------------------------------------------------------------------

#include <QClipboard>
#include <QCoreApplication>
#include <QGuiApplication>
#include <algorithm>

#include "src/console/ConsoleSyntaxHighlighter.h"
#include "src/logs/LogLines.h"
#include "src/logs/ServerLogDocument.h"
#include "src/players/PlayerLogLine.h"
#include "src/server/ServerManager.h"
#include "src/theme/ThemeManager.h"

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ConsoleDocument::ConsoleDocument(QObject* argp_parent)
    : QAbstractListModel(argp_parent)
{
    QObject::connect(&ServerManager::instance(), &ServerManager::consoleChanged,
                     this, [this](const QString& arg_id)
    {
        if(!mp_server || arg_id != mp_server->id()) return;
        if(!m_active) { m_dirty = true; return; }
        refresh();
    });
    QObject::connect(&ThemeManager::instance(), &ThemeManager::themeLoaded,
                     this, [this]()
    {
        if(!m_shownIndices.isEmpty())
            emit dataChanged(index(0), index(int(m_shownIndices.size()) - 1), {FORMATTED_ROLE});
    });
}

//---------------------------------------------------------------------------
// QAbstractListModel Overrides
//---------------------------------------------------------------------------
int ConsoleDocument::rowCount(const QModelIndex& arg_parent) const
{
    return arg_parent.isValid() ? 0 : int(m_shownIndices.size());
}

QVariant ConsoleDocument::data(const QModelIndex& arg_index, int arg_role) const
{
    if(!arg_index.isValid() || arg_index.row() < 0 || arg_index.row() >= m_shownIndices.size())
        return {};
    const int sourceRow = m_shownIndices[arg_index.row()];
    switch(arg_role)
    {
        case TEXT_ROLE: return m_lines[sourceRow];
        case FORMATTED_ROLE: return ConsoleSyntaxHighlighter::formatLineHtml(m_lines[sourceRow], m_searchText);
        case LEVEL_ROLE: return int(m_lineLevels[sourceRow]);
        default: return {};
    }
}

QHash<int, QByteArray> ConsoleDocument::roleNames() const
{
    return {{TEXT_ROLE, "lineText"}, {FORMATTED_ROLE, "formattedText"}, {LEVEL_ROLE, "level"}};
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
void ConsoleDocument::refresh()
{
    m_dirty = false;
    if(!mp_server)
    {
        m_cursorGeneration = m_cursorWritten = m_cursorTrimmedLines = 0;
        if(!m_lines.isEmpty()) mf_resetFromText({});
        else if(m_filterDirty) mf_applyFilter();
        return;
    }

    const ConsoleBufferHandler::Delta delta = ServerManager::instance().consoleDelta(
        mp_server->id(), m_cursorGeneration, m_cursorWritten, m_cursorTrimmedLines);
    m_cursorGeneration = delta.generation;
    m_cursorWritten = delta.totalWritten;
    m_cursorTrimmedLines = delta.totalTrimmedLines;

    if(delta.reset || !delta.text.isEmpty() || delta.trimmedLines > 0)
        applyDelta(delta.text, static_cast<qsizetype>(delta.trimmedLines), delta.reset);
    else if(m_filterDirty)
        mf_applyFilter();
}

void ConsoleDocument::clear()
{
    if(mp_server) ServerManager::instance().clearConsole(mp_server->id());
    else setSourceText({});
}

bool ConsoleDocument::copyToClipboard() const
{
    if(!qobject_cast<QGuiApplication*>(QCoreApplication::instance())) return false;
    const QString content = text();
    if(content.isEmpty() || !QGuiApplication::clipboard()) return false;
    QGuiApplication::clipboard()->setText(content);
    return true;
}

bool ConsoleDocument::copyRange(int arg_startRow, int arg_endRow) const
{
    if(!qobject_cast<QGuiApplication*>(QCoreApplication::instance())) return false;
    const QString content = rangeText(arg_startRow, arg_endRow);
    if(content.isEmpty() || !QGuiApplication::clipboard()) return false;
    QGuiApplication::clipboard()->setText(content);
    return true;
}

QString ConsoleDocument::rangeText(int arg_startRow, int arg_endRow) const
{
    if(m_shownIndices.isEmpty()) return {};
    const int last = int(m_shownIndices.size()) - 1;
    const int from = std::clamp(qMin(arg_startRow, arg_endRow), 0, last);
    const int to = std::clamp(qMax(arg_startRow, arg_endRow), 0, last);
    QStringList slice;
    slice.reserve(to - from + 1);
    for(int row = from; row <= to; ++row) slice.append(m_lines[m_shownIndices[row]]);
    return slice.join('\n');
}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ConsoleDocument::setSourceText(const QString& arg_rawText)
{
    m_cursorGeneration = m_cursorWritten = m_cursorTrimmedLines = 0;
    mf_resetFromText(arg_rawText);
}

void ConsoleDocument::applyDelta(const QString& arg_delta, qsizetype arg_trimmedLines, bool arg_reset)
{
    if(arg_reset || (arg_trimmedLines > 0 && arg_trimmedLines >= m_lines.size()))
    {
        mf_resetFromText(arg_delta);
        return;
    }

    const bool emitSignals = !m_filterDirty;
    if(arg_trimmedLines > 0) mf_trimFront(arg_trimmedLines, emitSignals);

    QString combined = arg_delta;
    if(m_hasPartialTail && !m_lines.isEmpty())
    {
        mf_popBack(emitSignals);
        combined.prepend(m_partialTailRaw);
    }

    if(!combined.isEmpty())
    {
        mf_updatePartialTail(combined);
        mf_appendLines(combined, emitSignals);
    }
    else if(m_lines.isEmpty())
    {
        m_hasPartialTail = false;
        m_partialTailRaw.clear();
    }

    if(!emitSignals) { mf_applyFilter(); return; }
    m_matchCount = m_searchText.isEmpty() ? 0 : int(m_shownIndices.size());
    mf_invalidateTextCache();
    emit textChanged();
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
Server* ConsoleDocument::server() const { return mp_server; }
bool ConsoleDocument::active() const { return m_active; }
int ConsoleDocument::levels() const { return m_levels; }
QString ConsoleDocument::searchText() const { return m_searchText; }

QString ConsoleDocument::text() const
{
    if(m_textDirty)
    {
        m_textDirty = false;
        QStringList shown;
        shown.reserve(m_shownIndices.size());
        for(const int row : m_shownIndices) shown.append(m_lines[row]);
        m_text = shown.join('\n');
    }
    return m_text;
}

int ConsoleDocument::totalLines() const { return int(m_lines.size()); }
int ConsoleDocument::shownLines() const { return int(m_shownIndices.size()); }
int ConsoleDocument::warnCount() const { return m_warnCount; }
int ConsoleDocument::errorCount() const { return m_errorCount; }
int ConsoleDocument::matchCount() const { return m_matchCount; }

void ConsoleDocument::setServer(Server* argp_server)
{
    if(argp_server == mp_server) return;
    mp_server = argp_server;
    m_cursorGeneration = m_cursorWritten = m_cursorTrimmedLines = 0;
    m_dirty = true;
    emit serverChanged();
    if(m_active) refresh();
}

void ConsoleDocument::setActive(bool arg_active)
{
    if(arg_active == m_active) return;
    m_active = arg_active;
    emit activeChanged();
    if(m_active)
    {
        if(m_dirty) refresh();
        else if(m_filterDirty) mf_applyFilter();
    }
}

void ConsoleDocument::setLevels(int arg_levels)
{
    if(arg_levels == m_levels) return;
    m_levels = arg_levels;
    emit levelsChanged();
    if(!m_active) { m_filterDirty = true; return; }
    mf_applyFilter();
}

void ConsoleDocument::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;
    m_searchText = arg_text;
    emit searchTextChanged();
    if(!m_active) { m_filterDirty = true; return; }
    mf_applyFilter();
}

//---------------------------------------------------------------------------
// Private Functions
//---------------------------------------------------------------------------
void ConsoleDocument::mf_resetFromText(const QString& arg_rawText)
{
    beginResetModel();
    m_lines.clear();
    m_lineLevels.clear();
    m_lineOwnLevels.clear();
    m_shownIndices.clear();
    m_warnCount = m_errorCount = 0;
    m_hasPartialTail = false;
    m_partialTailRaw.clear();
    m_filterDirty = false;

    if(!arg_rawText.isEmpty())
    {
        mf_updatePartialTail(arg_rawText);
        mf_appendLines(arg_rawText, false);
        for(qsizetype i = 0; i < m_lines.size(); ++i)
            if(mf_matches(m_lines[i], m_lineLevels[i])) m_shownIndices.append(int(i));
    }

    m_matchCount = m_searchText.isEmpty() ? 0 : int(m_shownIndices.size());
    mf_invalidateTextCache();
    endResetModel();
    emit textChanged();
}

void ConsoleDocument::mf_appendLines(const QString& arg_rawText, bool arg_emitModelSignals)
{
    const QStringList added = LogLines::split(PlayerLogLine::stripFormatting(arg_rawText));
    if(added.isEmpty()) return;

    int activeLevel = m_lineLevels.isEmpty() ? LEVEL_INFO : int(m_lineLevels.last());
    const int baseIndex = int(m_lines.size());
    QList<int> addedShown;

    m_lines.reserve(m_lines.size() + added.size());
    m_lineLevels.reserve(m_lineLevels.size() + added.size());
    m_lineOwnLevels.reserve(m_lineOwnLevels.size() + added.size());

    for(qsizetype i = 0; i < added.size(); ++i)
    {
        const QString& line = added[i];
        int own = 0;
        if(line.startsWith(QStringLiteral("> "))) activeLevel = LEVEL_INFO;
        else if((own = ServerLogDocument::levelOf(line)) != 0)
        {
            activeLevel = own;
            mf_adjustCount(own, 1);
        }

        m_lines.append(line);
        m_lineLevels.append(static_cast<quint8>(activeLevel));
        m_lineOwnLevels.append(static_cast<quint8>(own));
        if(arg_emitModelSignals && mf_matches(line, activeLevel))
            addedShown.append(baseIndex + int(i));
    }

    if(arg_emitModelSignals && !addedShown.isEmpty())
    {
        const int first = int(m_shownIndices.size());
        beginInsertRows(QModelIndex(), first, first + int(addedShown.size()) - 1);
        m_shownIndices.append(addedShown);
        endInsertRows();
    }
}

void ConsoleDocument::mf_trimFront(qsizetype arg_count, bool arg_emitModelSignals)
{
    const qsizetype count = qMin(arg_count, m_lines.size());
    if(count <= 0) return;

    for(qsizetype i = 0; i < count; ++i) mf_adjustCount(m_lineOwnLevels[i], -1);
    m_lines.remove(0, count);
    m_lineLevels.remove(0, count);
    m_lineOwnLevels.remove(0, count);
    if(!arg_emitModelSignals) return;

    qsizetype dropShown = 0;
    while(dropShown < m_shownIndices.size() && m_shownIndices[dropShown] < count) ++dropShown;
    if(dropShown > 0)
    {
        beginRemoveRows(QModelIndex(), 0, int(dropShown) - 1);
        m_shownIndices.remove(0, dropShown);
        endRemoveRows();
    }
    for(int& idx : m_shownIndices) idx -= int(count);
}

void ConsoleDocument::mf_popBack(bool arg_emitModelSignals)
{
    const int lastSource = int(m_lines.size()) - 1;
    if(lastSource < 0) return;

    mf_adjustCount(m_lineOwnLevels.last(), -1);
    m_lines.removeLast();
    m_lineLevels.removeLast();
    m_lineOwnLevels.removeLast();

    if(arg_emitModelSignals && !m_shownIndices.isEmpty() && m_shownIndices.last() == lastSource)
    {
        const int row = int(m_shownIndices.size()) - 1;
        beginRemoveRows(QModelIndex(), row, row);
        m_shownIndices.removeLast();
        endRemoveRows();
    }
}

void ConsoleDocument::mf_updatePartialTail(const QString& arg_rawCombined)
{
    if(arg_rawCombined.isEmpty() || arg_rawCombined.endsWith('\n'))
    {
        m_hasPartialTail = false;
        m_partialTailRaw.clear();
        return;
    }
    const qsizetype lastNewline = arg_rawCombined.lastIndexOf('\n');
    m_hasPartialTail = true;
    m_partialTailRaw = lastNewline >= 0 ? arg_rawCombined.mid(lastNewline + 1) : arg_rawCombined;
}

void ConsoleDocument::mf_applyFilter()
{
    m_filterDirty = false;
    beginResetModel();
    m_shownIndices.clear();
    m_shownIndices.reserve(m_lines.size());
    for(qsizetype i = 0; i < m_lines.size(); ++i)
        if(mf_matches(m_lines[i], m_lineLevels[i])) m_shownIndices.append(int(i));
    m_matchCount = m_searchText.isEmpty() ? 0 : int(m_shownIndices.size());
    mf_invalidateTextCache();
    endResetModel();
    emit textChanged();
}

void ConsoleDocument::mf_invalidateTextCache()
{
    m_textDirty = true;
    if(!m_text.isEmpty()) { m_text.clear(); m_text.squeeze(); }
}

bool ConsoleDocument::mf_matches(const QString& arg_line, int arg_level) const
{
    return (arg_level & m_levels)
           && (m_searchText.isEmpty() || arg_line.contains(m_searchText, Qt::CaseInsensitive));
}

void ConsoleDocument::mf_adjustCount(int arg_ownLevel, int arg_delta)
{
    if(arg_ownLevel == LEVEL_WARN) m_warnCount += arg_delta;
    else if(arg_ownLevel == LEVEL_ERROR) m_errorCount += arg_delta;
}
