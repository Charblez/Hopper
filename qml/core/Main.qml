//---------------------------------------------------------------------------
// Filename: Main.qml
// Author: Charles Bassani
// Description: Main qml form
//---------------------------------------------------------------------------
import Hopper 1.0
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
    width: 960
    height: 720

    minimumWidth: 960
    minimumHeight: 720

    visible: true
    title: qsTr("Hopper Server Manager")

    StackView
    {
        anchors.fill: parent
        initialItem: "../pages/HomePage.qml"
    }
}
