//---------------------------------------------------------------------------
// Filename: TestRunner.h
// Author: Charles Bassani
// Description: Runs several test classes from one executable while keeping
//              Qt Test's command line working as if they were one class
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QObject;

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//"settingsTests settingsPage" runs that function from whichever class has it
//and skips the others. Returns the number of failures, capped for exit codes.
int runTestClasses(const QList<QObject*>& tests, int argc, char** argv);
