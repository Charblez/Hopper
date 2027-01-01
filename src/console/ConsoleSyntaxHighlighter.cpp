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

    struct Span
    {
        qsizetype start = 0;
        qsizetype length = 0;
        QColor color;
        bool bold = false;
        bool demiBold = false;
    };

    QList<Span> sf_classifyLine(const QString& arg_text)
    {
        const ThemeManager& theme = ThemeManager::instance();
        QList<Span> spans;

        //1. Echoed user commands: "> gamemode creative Steve"
        if(arg_text.startsWith(QStringLiteral("> ")))
        {
            spans.append({0, 1, theme.primary0(), true, false});
            spans.append({1, arg_text.size() - 1, theme.primary1(), false, true});
            return spans;
        }

        //2. Standard Minecraft log lines
        const QRegularExpressionMatch match = k_headerRegex.match(arg_text);
        if(match.hasMatch())
        {
            const QString header = match.captured(1);
            const QString body = match.captured(2);
            const qsizetype headerLen = header.size();
            const qsizetype bodyLen = arg_text.size() - headerLen;

            const bool isError = header.contains(QStringLiteral("ERROR]"))
                                 || header.contains(QStringLiteral("FATAL]"));
            const bool isWarn = !isError && header.contains(QStringLiteral("WARN]"));

            if(isError) spans.append({0, headerLen, theme.bad(), true, false});
            else if(isWarn) spans.append({0, headerLen, theme.warning(), true, false});
            else spans.append({0, headerLen, theme.contrastDull(), false, false});

            if(bodyLen > 0)
            {
                if(isError) spans.append({headerLen, bodyLen, theme.bad(), false, false});
                else if(isWarn) spans.append({headerLen, bodyLen, theme.warning(), false, false});
                else if(body.contains(QStringLiteral("joined the game"))
                        || (body.contains(QStringLiteral("Done (")) && body.contains(QStringLiteral(")! For help, type"))))
                    spans.append({headerLen, bodyLen, theme.good(), false, true});
                else if(body.contains(QStringLiteral("left the game")))
                    spans.append({headerLen, bodyLen, theme.warning(), false, false});
                else
                    spans.append({headerLen, bodyLen, theme.contrast(), false, false});
            }
            return spans;
        }

        //3. Java stack trace / exception continuation lines
        if(arg_text.startsWith(QStringLiteral("\tat "))
           || arg_text.startsWith(QStringLiteral("    at "))
           || arg_text.startsWith(QStringLiteral("Caused by:"))
           || arg_text.startsWith(QStringLiteral("... ")))
        {
            QColor traceColor = theme.bad();
            traceColor.setAlphaF(0.82f);
            spans.append({0, arg_text.size(), traceColor, false, false});
            return spans;
        }

        spans.append({0, arg_text.size(), theme.contrast(), false, false});
        return spans;
    }

    QString sf_cssColor(const QColor& arg_color)
    {
        if(arg_color.alpha() >= 255) return arg_color.name();
        return QStringLiteral("rgba(%1,%2,%3,%4)")
            .arg(arg_color.red()).arg(arg_color.green()).arg(arg_color.blue())
            .arg(arg_color.alphaF(), 0, 'f', 2);
    }

    void sf_appendEscaped(QString& arg_out, QStringView arg_text, bool arg_atLineStart)
    {
        bool prevSpace = arg_atLineStart;
        for(const QChar ch : arg_text)
        {
            if(ch == '\t')
            {
                arg_out += QStringLiteral("&nbsp;&nbsp;&nbsp;&nbsp;");
                prevSpace = true;
            }
            else if(ch == ' ')
            {
                arg_out += prevSpace ? QStringLiteral("&nbsp;") : QStringLiteral(" ");
                prevSpace = true;
            }
            else
            {
                prevSpace = false;
                if(ch == '&') arg_out += QStringLiteral("&amp;");
                else if(ch == '<') arg_out += QStringLiteral("&lt;");
                else if(ch == '>') arg_out += QStringLiteral("&gt;");
                else if(ch == '"') arg_out += QStringLiteral("&quot;");
                else arg_out += ch;
            }
        }
    }

    void sf_appendStyled(QString& arg_out, QStringView arg_slice, const Span& arg_span,
                         bool arg_atLineStart, bool arg_match, const ThemeManager& arg_theme)
    {
        if(arg_slice.isEmpty()) return;

        if(arg_match)
        {
            arg_out += QStringLiteral("<span style=\"background-color:%1;color:%2;font-weight:700;\">")
                .arg(sf_cssColor(arg_theme.primaryFill()), sf_cssColor(arg_theme.contrast()));
        }
        else
        {
            arg_out += QStringLiteral("<span style=\"color:%1;").arg(sf_cssColor(arg_span.color));
            if(arg_span.bold) arg_out += QStringLiteral("font-weight:700;");
            else if(arg_span.demiBold) arg_out += QStringLiteral("font-weight:600;");
            arg_out += QStringLiteral("\">");
        }
        sf_appendEscaped(arg_out, arg_slice, arg_atLineStart);
        arg_out += QStringLiteral("</span>");
    }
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
// Public Functions
//---------------------------------------------------------------------------
QString ConsoleSyntaxHighlighter::formatLineHtml(const QString& arg_text, const QString& arg_searchText)
{
    if(arg_text.isEmpty()) return {};

    const ThemeManager& theme = ThemeManager::instance();
    const QList<Span> spans = sf_classifyLine(arg_text);

    QList<QPair<qsizetype, qsizetype>> matches;
    if(!arg_searchText.isEmpty())
    {
        qsizetype pos = 0;
        const qsizetype len = arg_searchText.size();
        while((pos = arg_text.indexOf(arg_searchText, pos, Qt::CaseInsensitive)) >= 0)
        {
            matches.append({pos, pos + len});
            pos += len;
        }
    }

    QString out;
    out.reserve(arg_text.size() * 2 + 64);
    qsizetype matchIdx = 0;
    const QStringView view(arg_text);

    for(const Span& span : spans)
    {
        qsizetype cursor = span.start;
        const qsizetype end = span.start + span.length;
        while(cursor < end)
        {
            while(matchIdx < matches.size() && matches[matchIdx].second <= cursor) ++matchIdx;
            if(matchIdx < matches.size() && matches[matchIdx].first < end)
            {
                const qsizetype hitStart = qMax(cursor, matches[matchIdx].first);
                const qsizetype hitEnd = qMin(end, matches[matchIdx].second);
                if(hitStart > cursor)
                    sf_appendStyled(out, view.mid(cursor, hitStart - cursor), span, cursor == 0, false, theme);
                sf_appendStyled(out, view.mid(hitStart, hitEnd - hitStart), span, hitStart == 0, true, theme);
                cursor = hitEnd;
            }
            else
            {
                sf_appendStyled(out, view.mid(cursor, end - cursor), span, cursor == 0, false, theme);
                cursor = end;
            }
        }
    }

    return out;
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
    for(const Span& span : sf_classifyLine(arg_text))
    {
        QTextCharFormat fmt;
        fmt.setForeground(span.color);
        if(span.bold) fmt.setFontWeight(QFont::Bold);
        else if(span.demiBold) fmt.setFontWeight(QFont::DemiBold);
        setFormat(int(span.start), int(span.length), fmt);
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
