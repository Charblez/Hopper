//---------------------------------------------------------------------------
// Filename: MotdEditor.qml
// Author: Charles Bassani
// Description: Two-line MOTD editor with formatting codes and a live preview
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
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    //Raw MOTD as Minecraft stores it, with § codes
    property string motd
    property string serverName
    property url iconSource
    property string maxPlayers: "20"
    property bool showPreview: true

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _editing: false
    property bool _syncing: false
    property StyledTextField _lastLine: lineOne

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal edited(string motd)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function sync()
    {
        //Loading text isn't an edit; re-encoding could change literal '&'s
        _syncing = true
        const lines = MotdFormatter.toEditable(motd).split("\n")
        lineOne.text = lines[0] || ""
        lineTwo.text = lines.slice(1).join(" ")
        _syncing = false
    }

    function commit()
    {
        if(_syncing) return

        const text = lineTwo.text.length > 0 ? lineOne.text + "\n" + lineTwo.text : lineOne.text
        const raw = MotdFormatter.fromEditable(text)
        if(raw === motd) return

        //Don't resync our own edit; it would move the cursor
        _editing = true
        motd = raw
        _editing = false
        edited(raw)
    }

    function insertCode(code)
    {
        const position = _lastLine.cursorPosition
        _lastLine.insert(position, "&" + code)
        _lastLine.forceActiveFocus()
        _lastLine.cursorPosition = position + 2
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    onMotdChanged: if(!_editing) sync()
    Component.onCompleted: sync()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    MotdPreview
    {
        visible: root.showPreview
        motd: root.motd
        serverName: root.serverName
        iconSource: root.iconSource
        maxPlayers: root.maxPlayers
    }

    StyledTextField /* Line One */
    {
        id: lineOne
        objectName: "motdLineOne"
        Layout.fillWidth: true
        placeholderText: qsTr("First line")
        onTextChanged: root.commit()
        onEditingChanged: if(editing) root._lastLine = lineOne
    }

    StyledTextField /* Line Two */
    {
        id: lineTwo
        objectName: "motdLineTwo"
        Layout.fillWidth: true
        placeholderText: qsTr("Second line (optional)")
        onTextChanged: root.commit()
        onEditingChanged: if(editing) root._lastLine = lineTwo
    }

    Flow /* Color & Format Codes */
    {
        Layout.fillWidth: true
        spacing: 4

        Repeater
        {
            model: MotdFormatter.colors

            Rectangle
            {
                required property var modelData
                width: 22
                height: 22
                radius: 4
                color: modelData.color
                border.width: ThemeManager.borderWidthPx
                border.color: swatchHover.hovered ? ThemeManager.primary0 : ThemeManager.surface3

                HoverHandler { id: swatchHover; cursorShape: Qt.PointingHandCursor }
                TapHandler { onTapped: root.insertCode(modelData.code) }

                StyledToolTip
                {
                    visible: swatchHover.hovered
                    text: modelData.name + "  &" + modelData.code
                }

                Behavior on border.color { StyledColorAnimation {} }
            }
        }

        Item { width: 8; height: 22 }

        Repeater
        {
            model: MotdFormatter.formats

            StyledButton
            {
                required property var modelData
                implicitWidth: implicitContentWidth + 16
                implicitHeight: 22
                secondary: true
                text: modelData.name
                onClicked: root.insertCode(modelData.code)
            }
        }
    }

}
