//---------------------------------------------------------------------------
// Filename: .qml
// Author: Charles Bassani
// Description:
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
Rectangle
{

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        StyledCheckBox
        {
            onClicked: _collapsed = !checked
        }
    }

    color: ThemeManager.surface1

    Layout.fillHeight: true

    implicitWidth: _collapsed ? 75 : 200

    Behavior on implicitWidth
    {
        NumberAnimation
        {
            duration: ThemeManager.transitionTime
            easing.type: Easing.OutCubic
        }
    }
    property bool _collapsed: false
}
