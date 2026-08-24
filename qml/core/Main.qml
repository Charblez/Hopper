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

    property alias mainContent: mainContent
    property alias sideBar: sideBar

    Item
    {
        id: mainContent
        anchors.fill: parent

        StackView
        {
            id: stackView
            anchors.top: parent.top
            anchors.left: sideBar.right
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            Layout.fillWidth: true
            Layout.fillHeight: true
            initialItem: "../pages/HomePage.qml"
        }

        SideBar
        {
            id: sideBar
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            stackView: stackView
        }



    }
}
