//---------------------------------------------------------------------------
// Filename: ClientTests.cpp
// Author: Charles Bassani
// Description: Runs the client and account tests that need no window
//---------------------------------------------------------------------------

#include <QCoreApplication>
#include <QStandardPaths>

#include "tests/client/AccountSessionTests.h"
#include "tests/client/AccountSignInTests.h"
#include "tests/client/ClientModelTests.h"
#include "tests/support/TestRunner.h"

//---------------------------------------------------------------------------
// Main
//---------------------------------------------------------------------------
int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QStandardPaths::setTestModeEnabled(true);

    AccountSignInTests accountSignInTests;
    AccountSessionTests accountSessionTests;
    ClientModelTests clientModelTests;
    return runTestClasses({&accountSignInTests, &accountSessionTests, &clientModelTests}, argc, argv);
}
