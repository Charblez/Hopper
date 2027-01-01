//---------------------------------------------------------------------------
// Filename: FakeMinecraft.h
// Author: Charles Bassani
// Description: Lets clientTests launch itself as a stand-in for the game
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <optional>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Exit code when this process was started with main class "FakeMinecraft",
//empty for a normal test run. -Dfake=hang stays open until it is closed and
//-Dfake=crash ends with an error; both print every argument first.
std::optional<int> runFakeMinecraft(int argc, char** argv);
