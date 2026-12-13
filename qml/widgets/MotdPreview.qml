//---------------------------------------------------------------------------
// Filename: MotdPreview.qml
// Author: Charles Bassani
// Description: Shows a MOTD the way the in-game server list does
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
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string motd
    property string serverName
    property url iconSource
    property string maxPlayers: "20"

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    implicitHeight: 76
    radius: ThemeManager.innerRadiusPx

    color: ThemeManager.surface0
    border.color: ThemeManager.surface3
    border.width: ThemeManager.borderWidthPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        anchors.fill: parent
        anchors.margins: 10

        ServerIcon /* Server Icon */
        {
            Layout.preferredWidth: 56
            Layout.preferredHeight: 56
            source: root.iconSource
            serverName: root.serverName
        }

        ColumnLayout /* Name & MOTD */
        {
            Layout.fillWidth: true
            spacing: 2

            RowLayout
            {
                Layout.fillWidth: true

                Text
                {
                    Layout.fillWidth: true
                    text: root.serverName
                    color: "#FFFFFF"
                    elide: Text.ElideRight
                    font.family: ThemeManager.font
                    font.pixelSize: 14
                }

                Text
                {
                    text: "0/" + root.maxPlayers
                    color: "#AAAAAA"
                    font.family: ThemeManager.font
                    font.pixelSize: 13
                }
            }

            Text
            {
                Layout.fillWidth: true
                textFormat: Text.RichText
                text: MotdFormatter.toHtml(root.motd)
                font.family: ThemeManager.font
                font.pixelSize: 13
                lineHeight: 1.1
                clip: true
            }
        }
    }
}
