//---------------------------------------------------------------------------
// Filename: Main.qml
// Author: Charles Bassani
// Description: Main qml form
//---------------------------------------------------------------------------
import Hopper_Rewrite 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ApplicationWindow
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")

    background: Rectangle
    {
        color: ThemeManager.surface0
    }

}
