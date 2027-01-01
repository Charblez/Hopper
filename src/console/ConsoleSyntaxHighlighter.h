//---------------------------------------------------------------------------
// Filename: ConsoleSyntaxHighlighter.h
// Author: Charles Bassani
// Description: Theme-aware syntax highlighter for live Minecraft console
//              output (timestamps, log levels, echoed commands, join/leave,
//              stack traces, and active search matches)
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QPointer>
#include <QQuickTextDocument>
#include <QSyntaxHighlighter>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class ConsoleSyntaxHighlighter : public QSyntaxHighlighter
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QQuickTextDocument* textDocument READ textDocument WRITE setTextDocument NOTIFY textDocumentChanged)
    Q_PROPERTY(QString searchText READ searchText WRITE setSearchText NOTIFY searchTextChanged)

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit ConsoleSyntaxHighlighter(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    Q_INVOKABLE static QString formatLineHtml(const QString& arg_text, const QString& arg_searchText = {});

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    QQuickTextDocument* textDocument() const;
    QString searchText() const;

    void setTextDocument(QQuickTextDocument* argp_doc);
    void setSearchText(const QString& arg_text);

protected:
    //-----------------------------------------------------------------------
    // QSyntaxHighlighter Overrides
    //-----------------------------------------------------------------------
    void highlightBlock(const QString& arg_text) override;

private:
    //-----------------------------------------------------------------------
    // Private Variables
    //-----------------------------------------------------------------------
    QPointer<QQuickTextDocument> mp_quickDocument;
    QString m_searchText;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void textDocumentChanged();
    void searchTextChanged();
};
