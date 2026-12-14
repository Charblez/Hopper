//---------------------------------------------------------------------------
// Filename: ConsoleDocument.h
// Author: Charles Bassani
// Description: Live console output model with ANSI stripping, level/search
//              filtering, warning/error counts, and clipboard/clear helpers
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QPointer>
#include <QStringList>

#include "../server/Server.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ConsoleDocument : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(Server* server READ server WRITE setServer NOTIFY serverChanged)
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

    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ConsoleDocument(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void clear();
    Q_INVOKABLE bool copyToClipboard() const;

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Directly feed text (useful for unit tests without a live process)
    void setSourceText(const QString& arg_rawText);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    Server* server() const;
    int levels() const;
    QString searchText() const;
    QString text() const;
    int totalLines() const;
    int shownLines() const;
    int warnCount() const;
    int errorCount() const;
    int matchCount() const;

    void setServer(Server* argp_server);
    void setLevels(int arg_levels);
    void setSearchText(const QString& arg_text);

private:
    //-----------------------------------------------------------------------
    // Private Functions
    //-----------------------------------------------------------------------
    void mf_applyFilter();

    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<Server> mp_server;
    int m_levels = LEVEL_ALL;
    QString m_searchText;

    QStringList m_lines;
    QList<int> m_lineLevels;
    QString m_text;
    int m_shownLines = 0;
    int m_warnCount = 0;
    int m_errorCount = 0;
    int m_matchCount = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void serverChanged();
    void levelsChanged();
    void searchTextChanged();
    void textChanged();
};
