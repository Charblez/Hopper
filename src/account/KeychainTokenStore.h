//---------------------------------------------------------------------------
// Filename: KeychainTokenStore.h
// Author: Charles Bassani
// Description: Keeps the refresh token in Windows Credential Manager, the
//              macOS keychain, GNOME's keyring or KWallet
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include "TokenStore_Base.h"

//---------------------------------------------------------------------------
// Class Definition
//---------------------------------------------------------------------------
class KeychainTokenStore : public TokenStore_Base
{
    //-----------------------------------------------------------------------
    // Qt Macros
    //-----------------------------------------------------------------------
    Q_OBJECT

public:
    //-----------------------------------------------------------------------
    // Constructors/Destructor
    //-----------------------------------------------------------------------
    explicit KeychainTokenStore(QObject* argp_parent = nullptr);

    //-----------------------------------------------------------------------
    // Public Functions
    //-----------------------------------------------------------------------
    //They run one at a time, in the order they were called
    void load() override;
    void save(const QString& arg_token) override;
    void clear() override;
};
