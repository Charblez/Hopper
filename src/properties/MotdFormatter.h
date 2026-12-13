//---------------------------------------------------------------------------
// Filename: MotdFormatter.h
// Author: Charles Bassani
// Description: Converts mc formatting codes in MOTDs for editing and preview
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QVariantList>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class MotdFormatter : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT
    Q_PROPERTY(QVariantList colors READ colors CONSTANT)
    Q_PROPERTY(QVariantList formats READ formats CONSTANT)

public:
    //-----------------------------------------------------------------------
    // Singleton Setup
    //-----------------------------------------------------------------------
    MotdFormatter(const MotdFormatter&) = delete;
    MotdFormatter(MotdFormatter&&) = delete;
    MotdFormatter& operator=(const MotdFormatter&) = delete;
    MotdFormatter& operator=(MotdFormatter&&) = delete;
    static MotdFormatter& instance();

    //-----------------------------------------------------------------------
    // Invokable Functions
    //-----------------------------------------------------------------------
    //Rich text for a Text item, rendered like the in-game server list
    Q_INVOKABLE static QString toHtml(const QString& arg_motd);

    //"§a" <-> "&a"; '&' is easier to type and is the common convention
    Q_INVOKABLE static QString toEditable(const QString& arg_motd);
    Q_INVOKABLE static QString fromEditable(const QString& arg_text);

    //Text without any codes
    Q_INVOKABLE static QString plainText(const QString& arg_motd);

    //-----------------------------------------------------------------------
    // Getters/Setters
    //-----------------------------------------------------------------------
    //{ code, name, color } for each of the 16 colors
    QVariantList colors() const;

    //{ code, name } for bold, italic and the other styles
    QVariantList formats() const;

private:
    //-----------------------------------------------------------------------
    // Private Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit MotdFormatter(QObject* argp_parent = nullptr) : QObject(argp_parent) {}
};
