//---------------------------------------------------------------------------
// Filename: FakeJava.h
// Author: Charles Bassani
// Description: Lets settingsTests launch itself as a harmless stand-in
//              for Java, never a real server
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <optional>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Exit code when this process was started as the stand-in ("-Xms...") or as the
//"--detach-probe" parent that must exit before it; empty for a normal test run
std::optional<int> runFakeJava(int argc, char** argv);
