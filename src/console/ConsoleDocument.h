//---------------------------------------------------------------------------
// Filename: ConsoleDocument.h
// Author: Charles Bassani
// Description: Virtualized live console output model with incremental
//              append/trim, ANSI stripping, level/search filtering, counts,
//              and clipboard/clear helpers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QAbstractListModel>
#include <QPointer>
#include <QStringList>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ConsoleDocument : public QAbstractListModel
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int levels READ levels WRITE setLevels NOTIFY levelsChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(int totalLines READ totalLines NOTIFY textChanged)
    Q_PROPERTY(int shownLines READ shownLines NOTIFY textChanged)
    Q_PROPERTY(int warnCount READ warnCount NOTIFY textChanged)
    Q_PROPERTY(int errorCount READ errorCount NOTIFY textChanged)
    Q_PROPERTY(int matchCount READ matchCount NOTIFY textChanged)

public:
    //-----------------------------------------------------------------------
    // Public Enumerations
    //-----------------------------------------------------------------------
    enum eLevel
    {
        LEVEL_INFO = 1,
        LEVEL_WARN = 2,
        LEVEL_ERROR = 4,
        LEVEL_ALL = LEVEL_INFO | LEVEL_WARN | LEVEL_ERROR
    };
    Q_ENUM(eLevel)

    enum eRoles
    {
        TEXT_ROLE = Qt::UserRole + 1,
        FORMATTED_ROLE,
        LEVEL_ROLE
    };

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ConsoleDocument(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // QAbstractListModel Overrides
    //-----------------------------------------------------------------------
    int rowCount(const QModelIndex& arg_parent = QModelIndex()) const override;
    QVariant data(const QModelIndex& arg_index, int arg_role) const override;
    QHash<int, QByteArray> roleNames() const override;

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool copyToClipboard() const;
    Q_INVOKABLE bool copyRange(int arg_startRow, int arg_endRow) const;
    QString rangeText(int arg_startRow, int arg_endRow) const;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Directly feed text (useful for unit tests without a live process)
    void setSourceText(const QString& arg_rawText);
    void applyDelta(const QString& arg_delta, qsizetype arg_trimmedLines, bool arg_reset);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    bool active() const;
    int levels() const;
    QString searchText() const;
    QString text() const;
    int totalLines() const;
    int shownLines() const;
    int warnCount() const;
    int errorCount() const;
    int matchCount() const;

    void setServer(Server* argp_server);
    void setActive(bool arg_active);
    void setLevels(int arg_levels);
    void setSearchText(const QString& arg_text);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_resetFromText(const QString& arg_rawText);
    void mf_appendLines(const QString& arg_rawText, bool arg_emitModelSignals);
    void mf_trimFront(qsizetype arg_count, bool arg_emitModelSignals);
    void mf_popBack(bool arg_emitModelSignals);
    void mf_updatePartialTail(const QString& arg_rawCombined);
    void mf_applyFilter();
    void mf_invalidateTextCache();
    bool mf_matches(const QString& arg_line, int arg_level) const;
    void mf_adjustCount(int arg_ownLevel, int arg_delta);

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    bool m_active = true;
    bool m_dirty = false;
    bool m_filterDirty = false;
    int m_levels = LEVEL_ALL;
    QString m_searchText;

    //Cursor into ServerManager's ConsoleBufferHandler for incremental pulls
    quint64 m_cursorGeneration = 0;
    quint64 m_cursorWritten = 0;
    quint64 m_cursorTrimmedLines = 0;
    bool m_hasPartialTail = false;
    QString m_partialTailRaw;

    QStringList m_lines;
    QList<quint8> m_lineLevels;
    QList<quint8> m_lineOwnLevels;
    QList<int> m_shownIndices;
    mutable QString m_text;
    mutable bool m_textDirty = true;
    int m_warnCount = 0;
    int m_errorCount = 0;
    int m_matchCount = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void activeChanged();
    void levelsChanged();
    void searchTextChanged();
    void textChanged();
};
