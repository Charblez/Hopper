//---------------------------------------------------------------------------
// Filename: MotdFormatter.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "MotdFormatter.h"
//---------------------------------------------------------------------------

#include <QVariantMap>

//---------------------------------------------------------------------------
// Macros
//---------------------------------------------------------------------------
#define SECTION_SIGN QChar(0x00A7)
#define MOTD_DEFAULT_COLOR "#AAAAAA"

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
namespace
{
    struct ColorCode
    {
        QChar code;
        const char* name;
        const char* color;
    };

    const ColorCode k_colors[] = {
        {'0', "Black", "#000000"}, {'1', "Dark Blue", "#0000AA"}, {'2', "Dark Green", "#00AA00"},
        {'3', "Dark Aqua", "#00AAAA"}, {'4', "Dark Red", "#AA0000"}, {'5', "Dark Purple", "#AA00AA"},
        {'6', "Gold", "#FFAA00"}, {'7', "Gray", "#AAAAAA"}, {'8', "Dark Gray", "#555555"},
        {'9', "Blue", "#5555FF"}, {'a', "Green", "#55FF55"}, {'b', "Aqua", "#55FFFF"},
        {'c', "Red", "#FF5555"}, {'d', "Light Purple", "#FF55FF"}, {'e', "Yellow", "#FFFF55"},
        {'f', "White", "#FFFFFF"}
    };

    const QString k_formatCodes = "klmnor";

    QString sf_colorFor(QChar arg_code)
    {
        for(const ColorCode& color : k_colors)
        {
            if(color.code == arg_code) return color.color;
        }
        return {};
    }

    bool sf_isCode(QChar arg_code)
    {
        const QChar code = arg_code.toLower();
        return !sf_colorFor(code).isEmpty() || k_formatCodes.contains(code);
    }

    struct Style
    {
        QString color = MOTD_DEFAULT_COLOR;
        bool bold = false;
        bool italic = false;
        bool underline = false;
        bool strike = false;
        bool obfuscated = false;

        QString openTag() const
        {
            QStringList css = {"color:" + color};
            if(bold) css << "font-weight:bold";
            if(italic) css << "font-style:italic";
            QStringList decorations;
            if(underline) decorations << "underline";
            if(strike) decorations << "line-through";
            if(!decorations.isEmpty()) css << "text-decoration:" + decorations.join(' ');
            //Obfuscated text cycles randomly in game; dim it to show it's hidden
            if(obfuscated) css << "background-color:rgba(255,255,255,64)";
            return "<span style=\"" + css.join(';') + "\">";
        }
    };
}

//---------------------------------------------------------------------------
// Singleton Setup
//---------------------------------------------------------------------------
MotdFormatter& MotdFormatter::instance()
{
    static MotdFormatter instance;
    return instance;
}

//---------------------------------------------------------------------------
// Invokable Functions
//---------------------------------------------------------------------------
QString MotdFormatter::toHtml(const QString& arg_motd)
{
    Style style;
    QString html = style.openTag();

    for(qsizetype i = 0; i < arg_motd.size(); ++i)
    {
        const QChar c = arg_motd[i];
        if(c == SECTION_SIGN && i + 1 < arg_motd.size() && sf_isCode(arg_motd[i + 1]))
        {
            const QChar code = arg_motd[++i].toLower();
            const QString color = sf_colorFor(code);

            //Colors and reset clear every style, as in game
            if(!color.isEmpty() || code == 'r')
            {
                style = Style();
                if(!color.isEmpty()) style.color = color;
            }
            else if(code == 'k') style.obfuscated = true;
            else if(code == 'l') style.bold = true;
            else if(code == 'm') style.strike = true;
            else if(code == 'n') style.underline = true;
            else if(code == 'o') style.italic = true;

            html += "</span>" + style.openTag();
            continue;
        }

        if(c == '\n') html += "<br>";
        else html += QString(c).toHtmlEscaped();
    }

    //pre-wrap keeps spaces next to color changes and repeated spaces
    return "<p style=\"white-space:pre-wrap; margin:0\">" + html + "</span></p>";
}

QString MotdFormatter::toEditable(const QString& arg_motd)
{
    QString text = arg_motd;
    for(qsizetype i = 0; i + 1 < text.size(); ++i)
    {
        if(text[i] == SECTION_SIGN && sf_isCode(text[i + 1])) text[i] = '&';
    }
    return text;
}

QString MotdFormatter::fromEditable(const QString& arg_text)
{
    QString motd = arg_text;
    for(qsizetype i = 0; i + 1 < motd.size(); ++i)
    {
        if(motd[i] == '&' && sf_isCode(motd[i + 1])) motd[i] = SECTION_SIGN;
    }
    return motd;
}

QString MotdFormatter::plainText(const QString& arg_motd)
{
    QString text;
    for(qsizetype i = 0; i < arg_motd.size(); ++i)
    {
        if(arg_motd[i] == SECTION_SIGN && i + 1 < arg_motd.size() && sf_isCode(arg_motd[i + 1])) ++i;
        else text += arg_motd[i];
    }
    return text;
}

//---------------------------------------------------------------------------
// Getters/Setters
//---------------------------------------------------------------------------
QVariantList MotdFormatter::colors() const
{
    QVariantList colors;
    for(const ColorCode& color : k_colors)
        colors.append(QVariantMap{{"code", QString(color.code)}, {"name", tr(color.name)}, {"color", color.color}});
    return colors;
}

QVariantList MotdFormatter::formats() const
{
    return {QVariantMap{{"code", "l"}, {"name", tr("Bold")}},
            QVariantMap{{"code", "o"}, {"name", tr("Italic")}},
            QVariantMap{{"code", "n"}, {"name", tr("Underline")}},
            QVariantMap{{"code", "m"}, {"name", tr("Strikethrough")}},
            QVariantMap{{"code", "k"}, {"name", tr("Obfuscated")}},
            QVariantMap{{"code", "r"}, {"name", tr("Reset")}}};
}

//---------------------------------------------------------------------------
// Private Constructors/Destructor
//---------------------------------------------------------------------------
MotdFormatter::MotdFormatter(QObject* argp_parent)
    : QObject(argp_parent) {}
