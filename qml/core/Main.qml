import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

import Hopper_Rewrite 1.0

ApplicationWindow {
    width: 640
    height: 480
    visible: true
    title: qsTr("Hello World")

    background: Rectangle
    {
        anchors.fill: parent
        color: ThemeManager.primary0

    }
}
