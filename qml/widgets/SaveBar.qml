//---------------------------------------------------------------------------
// Filename: SaveBar.qml
// Author: Charles Bassani
// Description: Slides in while a page has unsaved edits, names them, and
//              saves or discards them together
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property UnsavedEdits edits

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _hasProblem: edits.problem.length > 0
    readonly property string _message: _hasProblem ? edits.problem
                                     : edits.dirty ? qsTr("Unsaved: %1").arg(edits.summary) : ""
    property string _shownMessage: ""    //Stays while the bar slides out
    property real _reveal: edits.dirty ? 1.0 : 0.0

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    implicitHeight: bar.implicitHeight * _reveal
    visible: _reveal > 0
    opacity: _reveal
    clip: true
    on_MessageChanged: if(_message.length > 0) _shownMessage = _message

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on _reveal { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle
    {
        id: bar
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: implicitHeight
        implicitHeight: row.implicitHeight + ThemeManager.contentSpacingPx * 2
        radius: ThemeManager.outerRadiusPx
        color: ThemeManager.surface1
        border.color: root._hasProblem ? ThemeManager.bad : ThemeManager.primary0
        border.width: ThemeManager.borderWidthPx

        StyledRowLayout
        {
            id: row
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.leftMargin: ThemeManager.contentSpacingPx * 2
            anchors.rightMargin: ThemeManager.contentSpacingPx

            StyledText
            {
                objectName: "saveBarMessage"
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                textFormat: Text.PlainText
                color: root._hasProblem ? ThemeManager.bad : ThemeManager.contrast
                text: root._shownMessage
            }

            StyledButton
            {
                objectName: "discardButton"
                implicitWidth: 110
                iconSize: 15
                iconSource: "../../rsc/icons/undo.svg"
                text: qsTr("Discard")
                secondary: true
                onClicked: root.edits.revert()
            }

            StyledButton
            {
                objectName: "saveButton"
                implicitWidth: 100
                iconSize: 15
                iconSource: "../../rsc/icons/check.svg"
                text: qsTr("Save")
                enabled: root.edits.valid
                onClicked: root.edits.save()
            }
        }
    }
}
