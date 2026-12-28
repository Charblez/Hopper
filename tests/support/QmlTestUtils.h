//---------------------------------------------------------------------------
// Filename: QmlTestUtils.h
// Author: Charles Bassani
// Description: Object lookup, screenshots and warning collection for QML
//              tests
//---------------------------------------------------------------------------
#pragma once
//---------------------------------------------------------------------------

#include <QString>
#include <QStringList>

//---------------------------------------------------------------------------
// Forward Declarations
//---------------------------------------------------------------------------
class QObject;
class QQuickWindow;
class QSignalSpy;

//---------------------------------------------------------------------------
// Functions
//---------------------------------------------------------------------------
//Saves a frame when HOPPER_TEST_SCREENSHOT_DIR is set
void capture(QQuickWindow& window, const QString& name);

//Repeater and popup content isn't reachable through QObject children alone
QObject* findObject(QObject* root, const QString& name);

//Messages collected by a spy on QQmlEngine::warnings
QStringList warningsOf(const QSignalSpy& spy);
