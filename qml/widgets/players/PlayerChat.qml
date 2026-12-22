//---------------------------------------------------------------------------
// Filename: PlayerChat.qml
// Author: Charles Bassani
// Description: What a player wrote since the server started
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property var lines: []        //Objects with a time and a text

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: 4

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText
    {
        text: qsTr("Chat this session")
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    Repeater
    {
        model: root.lines

        StyledRowLayout
        {
            id: line
            required property var modelData
            Layout.fillWidth: true

            StyledText
            {
                Layout.alignment: Qt.AlignTop
                text: Qt.formatTime(line.modelData.time, "hh:mm")
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                text: line.modelData.text
                textFormat: Text.PlainText
                font: ThemeManager.captionFont
                wrapMode: Text.Wrap
                elide: Text.ElideNone
            }
        }
    }
}
