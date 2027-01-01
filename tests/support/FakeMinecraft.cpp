//---------------------------------------------------------------------------
// Filename: FakeMinecraft.cpp
// Author: Charles Bassani
//---------------------------------------------------------------------------
#include "FakeMinecraft.h"
//---------------------------------------------------------------------------

#include <QByteArray>
#include <QThread>
#include <cstdio>

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
std::optional<int> runFakeMinecraft(int argc, char** argv)
{
    QByteArrayList arguments;
    for(int i = 1; i < argc; ++i) arguments.append(argv[i]);
    if(!arguments.contains("FakeMinecraft")) return std::nullopt;

    std::printf("%s\n", arguments.join(' ').constData());
    std::fflush(stdout);
    if(arguments.contains("-Dfake=hang")) QThread::sleep(30);
    return arguments.contains("-Dfake=crash") ? 7 : 0;
}
