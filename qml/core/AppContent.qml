//---------------------------------------------------------------------------
// Filename: AppContent.qml
// Author: Charles Bassani
// Description: Created only after the startup worker has returned the managers
//              and their models to the UI thread.
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Controls.Basic

Item
{
    property alias sideBar: sideBar

    StackView
    {
        id: stackView
        anchors.top: parent.top
        anchors.left: sideBar.right
        anchors.right: parent.right
        anchors.bottom: parent.bottom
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

    NotificationOverlay
    {
        anchors.fill: parent
    }
}
