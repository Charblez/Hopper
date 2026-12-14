//---------------------------------------------------------------------------
// Filename: MotdPreview.qml
// Author: Charles Bassani
// Description: Authentic Minecraft multiplayer server list entry preview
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
    property string motd
    property string serverName
    property url iconSource
    property string maxPlayers: "20"

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int _inset: ThemeManager.borderWidthPx
    readonly property int _iconSize: 64
    readonly property string _initials:
    {
        if(root.serverName && root.serverName.trim().length > 0)
        {
            const parts = root.serverName.trim().split(/\s+/)
            return (parts[0][0] + (parts.length > 1 && parts[1].length > 0 ? parts[1][0] : "")).toUpperCase()
        }
        return "MC"
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    //64px flush server icon + border top/bottom = zero gap around icon
    implicitHeight: _iconSize + _inset * 2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    //Tiled dirt background + flush 64x64 server icon clipped to square inner frame
    Rectangle
    {
        anchors.fill: parent
        anchors.margins: root._inset
        color: "#221912"
        clip: true

        //Tiled Minecraft dirt block background
        Image
        {
            anchors.fill: parent
            source: "../../rsc/icons/mc_dirt.svg"
            sourceSize: Qt.size(48, 48)
            fillMode: Image.Tile
            smooth: false
        }

        //Subtle dark vignette like Minecraft's multiplayer list panel
        Rectangle
        {
            anchors.fill: parent
            gradient: Gradient
            {
                GradientStop { position: 0.0; color: Qt.rgba(0, 0, 0, 0.34) }
                GradientStop { position: 0.16; color: Qt.rgba(0, 0, 0, 0.14) }
                GradientStop { position: 0.84; color: Qt.rgba(0, 0, 0, 0.14) }
                GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.38) }
            }
        }

        //Flush 64x64 server icon (zero gap on left, top, and bottom)
        Rectangle
        {
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: root._iconSize
            color: "#1e1e1e"

            Image
            {
                anchors.fill: parent
                visible: root.iconSource.toString().length > 0
                source: root.iconSource
                fillMode: Image.PreserveAspectCrop
                smooth: false
            }

            Text
            {
                anchors.centerIn: parent
                visible: root.iconSource.toString().length === 0
                text: root._initials
                color: "#888888"
                font.family: ThemeManager.monoFont
                font.pixelSize: 22
                font.bold: true
            }

            //Crisp 1px divider separating square icon edge from dirt text area
            Rectangle
            {
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: 1
                color: Qt.rgba(0, 0, 0, 0.55)
            }
        }
    }

    //Crisp un-masked Minecraft text & ping bars
    ColumnLayout
    {
        anchors.fill: parent
        anchors.leftMargin: root._inset + root._iconSize + 12
        anchors.rightMargin: root._inset + 12
        anchors.topMargin: root._inset + 6
        anchors.bottomMargin: root._inset + 6
        spacing: 2

        RowLayout /* Server Name + Player Count + Signal Bars */
        {
            Layout.fillWidth: true
            spacing: 8

            Item /* Drop-shadowed Server Name */
            {
                Layout.fillWidth: true
                implicitHeight: nameFg.implicitHeight

                Text
                {
                    x: 1.5
                    y: 1.5
                    width: parent.width
                    text: root.serverName
                    color: "#3F3F3F"
                    elide: Text.ElideRight
                    font.family: ThemeManager.monoFont
                    font.pixelSize: 15
                    font.bold: true
                }

                Text
                {
                    id: nameFg
                    width: parent.width
                    text: root.serverName
                    color: "#FFFFFF"
                    elide: Text.ElideRight
                    font.family: ThemeManager.monoFont
                    font.pixelSize: 15
                    font.bold: true
                }
            }

            Item /* Drop-shadowed 0/maxPlayers */
            {
                implicitWidth: playersFg.implicitWidth
                implicitHeight: playersFg.implicitHeight

                Text
                {
                    x: 1.5
                    y: 1.5
                    text: "0/" + root.maxPlayers
                    color: "#2A2A2A"
                    font.family: ThemeManager.monoFont
                    font.pixelSize: 13
                    font.bold: true
                }

                Text
                {
                    id: playersFg
                    text: "0/" + root.maxPlayers
                    color: "#AAAAAA"
                    font.family: ThemeManager.monoFont
                    font.pixelSize: 13
                    font.bold: true
                }
            }

            Row /* Authentic 5-bar Minecraft green ping icon */
            {
                spacing: 2
                Layout.alignment: Qt.AlignVCenter

                Repeater
                {
                    model: [4, 6, 8, 10, 12]

                    Item
                    {
                        required property int modelData
                        width: 3
                        height: 12

                        Rectangle /* Pixel drop shadow */
                        {
                            x: 1
                            y: parent.height - modelData + 1
                            width: 3
                            height: modelData
                            color: "#003B00"
                        }

                        Rectangle /* Green bar */
                        {
                            x: 0
                            y: parent.height - modelData
                            width: 3
                            height: modelData
                            color: "#00FF00"
                        }
                    }
                }
            }
        }

        Item /* Drop-shadowed 2-line MOTD */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            Text
            {
                x: 1.5
                y: 1.5
                width: parent.width
                textFormat: Text.RichText
                text: MotdFormatter.toHtml(root.motd)
                color: "#2A2A2A"
                opacity: 0.55
                font.family: ThemeManager.monoFont
                font.pixelSize: 13
                lineHeight: 1.15
            }

            Text
            {
                width: parent.width
                textFormat: Text.RichText
                text: MotdFormatter.toHtml(root.motd)
                font.family: ThemeManager.monoFont
                font.pixelSize: 13
                lineHeight: 1.15
            }
        }
    }

    Rectangle /* Outer square frame */
    {
        anchors.fill: parent
        color: "transparent"
        border.color: ThemeManager.surface3
        border.width: ThemeManager.borderWidthPx
    }
}
