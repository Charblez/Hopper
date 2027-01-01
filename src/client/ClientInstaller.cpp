//---------------------------------------------------------------------------
// Filename: ClientInstaller.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "ClientInstaller.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
ClientInstaller::ClientInstaller(QObject* argp_parent) : QObject(argp_parent) {}

//---------------------------------------------------------------------------
// Public Functions
//---------------------------------------------------------------------------
void ClientInstaller::start(const ClientInstallRequest&) { emit failed("Not implemented"); }
void ClientInstaller::cancel() {}
