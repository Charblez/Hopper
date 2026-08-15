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

    Item
    {
        id: mainContent
        anchors.fill: parent

        RowLayout
        {
            anchors.fill: parent
            spacing: 0

            SideBar {}

            StackView
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                initialItem: "../pages/HomePage.qml"
            }
        }
    }
}
