//---------------------------------------------------------------------------
// Filename: SaveBar.qml
// Author: Charles Bassani
// Description: Bar with a status message and Revert / Save buttons
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property color accent: ThemeManager.primary0
    property string message: ""
    property color messageColor: ThemeManager.contrast
    property bool wrapMessage: false
    property bool buttonsVisible: true
    property bool revertEnabled: true
    property bool saveEnabled: true

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias saveButton: saveButton

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal revertRequested()
    signal saveRequested()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: row.implicitHeight + ThemeManager.contentSpacingPx * 2
    radius: ThemeManager.outerRadiusPx
    color: ThemeManager.surface1
    border.color: accent
    border.width: ThemeManager.borderWidthPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        id: row
        anchors.fill: parent
        anchors.leftMargin: ThemeManager.contentSpacingPx * 2
        anchors.rightMargin: ThemeManager.contentSpacingPx * 1.5
        anchors.topMargin: ThemeManager.contentSpacingPx
        anchors.bottomMargin: ThemeManager.contentSpacingPx
        spacing: ThemeManager.contentSpacingPx * 1.25

        Rectangle /* Status Dot */
        {
            width: 8
            height: 8
            radius: 4
            color: root.accent
        }

        StyledText
        {
            Layout.fillWidth: true
            wrapMode: root.wrapMessage ? Text.WordWrap : Text.NoWrap
            color: root.messageColor
            text: root.message
        }

        StyledButton
        {
            implicitWidth: 100
            iconSize: 15
            iconSource: "../../rsc/icons/undo.svg"
            text: qsTr("Revert")
            secondary: true
            visible: root.buttonsVisible
            enabled: root.revertEnabled
            onClicked: root.revertRequested()
        }

        StyledButton
        {
            id: saveButton
            implicitWidth: 100
            iconSize: 15
            iconSource: "../../rsc/icons/check.svg"
            text: qsTr("Save")
            visible: root.buttonsVisible
            enabled: root.saveEnabled
            onClicked: root.saveRequested()
        }
    }
}
