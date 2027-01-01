//---------------------------------------------------------------------------
// Filename: LoaderInstaller_Base.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "LoaderInstaller_Base.h"
//---------------------------------------------------------------------------

//---------------------------------------------------------------------------
// Public Constructors/Destructor
//---------------------------------------------------------------------------
LoaderInstaller_Base::LoaderInstaller_Base(QObject* argp_parent) : QObject(argp_parent) {}

LoaderInstaller_Base* LoaderInstaller_Base::create(FlavorInfo::eFlavors, QObject*) { return nullptr; }
