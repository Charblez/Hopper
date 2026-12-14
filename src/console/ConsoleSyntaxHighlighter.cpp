//---------------------------------------------------------------------------
// Filename: ConsoleSyntaxHighlighter.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ConsoleSyntaxHighlighter.h"
//---------------------------------------------------------------------------

#include <QRegularExpression>
#include <QTextCharFormat>

#include "src/theme/ThemeManager.h"

//---------------------------------------------------------------------------
// Internal Helpers
//---------------------------------------------------------------------------
namespace
{
    //Matches leading "[HH:MM:SS]" or "[HH:MM:SS LEVEL]:" and optional "[Thread/LEVEL]:"
    const QRegularExpression k_headerRegex(QStringLiteral(R"(^(\[[^\]]+\](?:\s+\[[^\]]+\])?:)(.*)$)"));
}

//---------------------------------------------------------------------------
// Constructors/Destructor
//---------------------------------------------------------------------------
ConsoleSyntaxHighlighter::ConsoleSyntaxHighlighter(QObject* argp_parent)
    : QSyntaxHighlighter(argp_parent)
{
    QObject::connect(&ThemeManager::instance(), &ThemeManager::themeLoaded,
                     this, &QSyntaxHighlighter::rehighlight);
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QQuickTextDocument* ConsoleSyntaxHighlighter::textDocument() const { return mp_quickDocument; }
QString ConsoleSyntaxHighlighter::searchText() const { return m_searchText; }

void ConsoleSyntaxHighlighter::setTextDocument(QQuickTextDocument* argp_doc)
{
    if(argp_doc == mp_quickDocument) return;
    mp_quickDocument = argp_doc;
    setDocument(mp_quickDocument ? mp_quickDocument->textDocument() : nullptr);
    emit textDocumentChanged();
}

void ConsoleSyntaxHighlighter::setSearchText(const QString& arg_text)
{
    if(arg_text == m_searchText) return;
    m_searchText = arg_text;
    emit searchTextChanged();
    rehighlight();
}

//---------------------------------------------------------------------------
// QSyntaxHighlighter Overrides
//---------------------------------------------------------------------------
void ConsoleSyntaxHighlighter::highlightBlock(const QString& arg_text)
{
    if(arg_text.isEmpty()) return;

    const ThemeManager& theme = ThemeManager::instance();

    //1. Echoed user commands: "> gamemode creative Steve"
    if(arg_text.startsWith(QStringLiteral("> ")))
    {
        QTextCharFormat promptFmt;
        promptFmt.setForeground(theme.primary0());
        promptFmt.setFontWeight(QFont::Bold);
        setFormat(0, 1, promptFmt);

        QTextCharFormat cmdFmt;
        cmdFmt.setForeground(theme.primary1());
        cmdFmt.setFontWeight(QFont::DemiBold);
        setFormat(1, arg_text.size() - 1, cmdFmt);
    }
    //2. Standard Minecraft log lines
    else
    {
        const QRegularExpressionMatch match = k_headerRegex.match(arg_text);
        if(match.hasMatch())
        {
            const QString header = match.captured(1);
            const QString body = match.captured(2);
            const int headerLen = header.size();
            const int bodyStart = headerLen;
            const int bodyLen = arg_text.size() - bodyStart;

            const bool isError = header.contains(QStringLiteral("ERROR]"))
                                 || header.contains(QStringLiteral("FATAL]"));
            const bool isWarn = !isError && header.contains(QStringLiteral("WARN]"));

            QTextCharFormat headerFmt;
            if(isError)
            {
                headerFmt.setForeground(theme.bad());
                headerFmt.setFontWeight(QFont::Bold);
            }
            else if(isWarn)
            {
                headerFmt.setForeground(theme.warning());
                headerFmt.setFontWeight(QFont::Bold);
            }
            else
            {
                headerFmt.setForeground(theme.contrastDull());
            }
            setFormat(0, headerLen, headerFmt);

            if(bodyLen > 0)
            {
                QTextCharFormat bodyFmt;
                if(isError)
                {
                    bodyFmt.setForeground(theme.bad());
                }
                else if(isWarn)
                {
                    bodyFmt.setForeground(theme.warning());
                }
                else if(body.contains(QStringLiteral("joined the game"))
                        || (body.contains(QStringLiteral("Done (")) && body.contains(QStringLiteral(")! For help, type"))))
                {
                    bodyFmt.setForeground(theme.good());
                    bodyFmt.setFontWeight(QFont::DemiBold);
                }
                else if(body.contains(QStringLiteral("left the game")))
                {
                    bodyFmt.setForeground(theme.warning());
                }
                else
                {
                    bodyFmt.setForeground(theme.contrast());
                }
                setFormat(bodyStart, bodyLen, bodyFmt);
            }
        }
        //3. Java stack trace / exception continuation lines
        else if(arg_text.startsWith(QStringLiteral("\tat "))
                || arg_text.startsWith(QStringLiteral("    at "))
                || arg_text.startsWith(QStringLiteral("Caused by:"))
                || arg_text.startsWith(QStringLiteral("... ")))
        {
            QTextCharFormat traceFmt;
            QColor traceColor = theme.bad();
            traceColor.setAlphaF(0.82f);
            traceFmt.setForeground(traceColor);
            setFormat(0, arg_text.size(), traceFmt);
        }
    }

    //4. Active search match highlights
    if(!m_searchText.isEmpty())
    {
        QTextCharFormat matchFmt;
        matchFmt.setBackground(theme.primaryFill());
        matchFmt.setForeground(theme.contrast());
        matchFmt.setFontWeight(QFont::Bold);

        qsizetype pos = 0;
        const qsizetype len = m_searchText.size();
        while((pos = arg_text.indexOf(m_searchText, pos, Qt::CaseInsensitive)) >= 0)
        {
            setFormat(int(pos), int(len), matchFmt);
            pos += len;
        }
    }
}
