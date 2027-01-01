//---------------------------------------------------------------------------
// Filename: FakeProcessor.h
// Author: Charles Bassani
// Description: Lets clientTests launch itself as the Java that runs a loader
//              installer's steps
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <optional>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Exit code when this process was started as "-cp <jars> <main class> <args>",
//empty for a normal test run. Arguments are actions:
//  write <file> <text>, log <file> <text>, fail <message>, hang <file>
std::optional<int> runFakeProcessor(int argc, char** argv);
