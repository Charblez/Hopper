//---------------------------------------------------------------------------
// Filename: ServerLogDocument.h
// Author: Charles Bassani
// Description: One log file, filtered by level and search text, following
//              new output incrementally while it's being written
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QFileSystemWatcher>
#include <QObject>
#include <QStringList>
#include <QTimer>
#include <atomic>
#include <memory>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ServerLogDocument : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QString filePath READ filePath WRITE setFilePath NOTIFY filePathChanged)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(int levels READ levels WRITE setLevels NOTIFY levelsChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)
    Q_PROPERTY(QString text READ text NOTIFY textChanged)
    Q_PROPERTY(int totalLines READ totalLines NOTIFY textChanged)
    Q_PROPERTY(int shownLines READ shownLines NOTIFY textChanged)
    Q_PROPERTY(bool truncated READ truncated NOTIFY textChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY textChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)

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

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ServerLogDocument(QObject* argp_parent = nullptr);
    ~ServerLogDocument();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void reload();

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Level of one line; 0 when it has none of its own
    static int levelOf(const QString& arg_line);

    //Bytes read on the most recent load (for incremental-tail tests)
    qint64 lastBytesRead() const;

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QString filePath() const;
    bool active() const;
    int levels() const;
    QString searchText() const;
    QString text() const;
    int totalLines() const;
    int shownLines() const;
    bool truncated() const;
    QString errorText() const;
    bool loading() const;

    void setFilePath(const QString& arg_path);
    void setActive(bool arg_active);
    void setLevels(int arg_levels);
    void setSearchText(const QString& arg_text);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_startLoad(bool arg_clearCurrent);
    void mf_clearState();
    void mf_resetTailState();
    void mf_cancelPending();
    void mf_setLoading(bool arg_loading);
    void mf_applyFilter();
    void mf_watch();
    void mf_unwatch();
    void mf_trimRetainedBytes();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QString m_filePath;
    bool m_active = true;
    bool m_dirty = false;
    int m_levels = LEVEL_ALL;
    QString m_searchText;

    //Incremental tail cursor for plain (non-gzip) log files
    qint64 m_fileOffset = 0;
    QByteArray m_headFingerprint;
    QByteArray m_partialTailBytes;
    qint64 m_lastBytesRead = 0;
    QList<qsizetype> m_lineBytes;
    qint64 m_totalRetainedBytes = 0;

    QStringList m_lines;
    QList<int> m_lineLevels;
    QString m_text;
    int m_shownLines = 0;
    bool m_truncated = false;
    QString m_errorText;
    bool m_loading = false;
    quint64 m_generation = 0;
    std::shared_ptr<std::atomic_bool> m_cancelFlag;

    QFileSystemWatcher m_watcher;
    QTimer m_reloadTimer;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void filePathChanged();
    void activeChanged();
    void levelsChanged();
    void searchTextChanged();
    void textChanged();
    void loadingChanged();
};
