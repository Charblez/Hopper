//---------------------------------------------------------------------------
// Filename: StyledComboItem.qml
// Author: Charles Bassani
// Description: Popup row for StyledCombo with an optional detail label
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ItemDelegate
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string detail: ""
    property bool selected: false

    property color textColor: ThemeManager.contrast
    property color detailColor: ThemeManager.contrastDull
    property color backgroundColor: "transparent"
    property color backgroundColorSelected: ThemeManager.surface1

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: ListView.view ? ListView.view.width : implicitWidth
    implicitHeight: ThemeManager.fieldHeightPx
    hoverEnabled: true
    padding: 0
    background: null

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: Rectangle
    {
        radius: ThemeManager.innerRadiusPx
        color: root.selected || root.hovered ? root.backgroundColorSelected : root.backgroundColor

        Behavior on color { StyledColorAnimation {} }

        StyledRowLayout
        {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8

            StyledText /* Item Text */
            {
                Layout.fillWidth: true
                text: root.text
                color: root.textColor
                font: ThemeManager.captionFont
            }

            StyledText /* Item Detail */
            {
                Layout.maximumWidth: root.width / 2
                text: root.detail
                color: root.detailColor
                font: ThemeManager.captionFont
            }
        }
    }
}
