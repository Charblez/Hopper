//---------------------------------------------------------------------------
// Filename: TokenStore_Base.h
// Author: Charles Bassani
// Description: Where the Microsoft refresh token is kept between runs
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QObject>
#include <QString>

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class TokenStore_Base : public QObject
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit TokenStore_Base(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //Answers with loaded or loadFailed
    virtual void load() = 0;
    virtual void save(const QString& arg_token) = 0;
    virtual void clear() = 0;

signals:
    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    void loaded(const QString& arg_token);      //Empty when none is saved
    void loadFailed(const QString& arg_reason);
    void saveFailed(const QString& arg_reason);
    void clearFailed(const QString& arg_reason);
};
