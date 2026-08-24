//---------------------------------------------------------------------------
// Filename: ServerCard.qml
// Author: Charles Bassani
// Description: Widget for displaying server information on home page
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
Item
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: root.size
    implicitHeight: implicitWidth + 100

    Layout.preferredWidth: implicitWidth
    Layout.preferredHeight: implicitHeight

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler
    {
        id: hoverHandler
    }

    MouseArea
    {
        id: mouseArea
        anchors.fill: parent
        onClicked: root.clicked(server.id)
        cursorShape: Qt.PointingHandCursor
    }

    //-------------------------------------------------------------------
    // Content
    //-------------------------------------------------------------------
    ColumnLayout
    {
        anchors.fill: parent
        spacing: 0

        //-------------------------------------------------------------------
        // Icon
        //-------------------------------------------------------------------
        ServerIcon
        {
            id: icon
            implicitWidth: root.implicitWidth
            implicitHeight: root.implicitWidth
            url: server.iconPath
            topLeftRadius: ThemeManager.innerRadiusPx
            topRightRadius: ThemeManager.innerRadiusPx
            radius: 0
            serverName: server.name
            font.pixelSize: 60

            blur: (hoverHandler.hovered && _startable) || _stoppable
            zoom: (hoverHandler.hovered && _startable) || _stoppable

            //-------------------------------------------------------------------
            // Start/Stop Button
            //-------------------------------------------------------------------
            StyledButton
            {
                anchors.centerIn: parent
                backgroundColor: _startable ? ThemeManager.good : ThemeManager.bad
                backgroundColorHovered: backgroundColor
                backgroundColorClicked: backgroundColor
                borderWidth: 0

                iconSource: _startable ? "../../rsc/icons/play.svg" : "../../rsc/icons/stop.svg"
                iconSize: 24

                width: ThemeManager.fieldHeightPx * 1.75
                height: width

                enabled: opacity > 0
                opacity: (hoverHandler.hovered && _startable) || _stoppable ? 1.0 : 0.0

                onClicked:
                {
                    if(_startable) ServerManager.startServer(server.id)
                    if(_stoppable) ServerManager.stopServer(server.id)
                }

                Behavior on opacity
                {
                    NumberAnimation
                    {
                        duration: ThemeManager.transitionTime
                        easing.type: Easing.OutCubic
                    }
                }
            }

            StyledCheckBox
            {
                iconSource: "../../rsc/icons/star.svg"
                iconSize: 24
                backgroundColor: "transparent"
                backgroundColorHovered: "transparent"
                backgroundColorChecked: "transparent"

                borderColor: "transparent"
                borderColorHovered: "transparent"
                borderColorChecked: "transparent"

                iconColor: checked ? ThemeManager.warning
                           : hoverHandler.hovered ? ThemeManager.contrastDull : "transparent"
                iconColorHovered: iconColor

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: ThemeManager.contentSpacingPx

                checked: server.favorited
                onClicked: server.favorited = checked
            }
        }

        //-------------------------------------------------------------------
        // Server Info Content Background
        //-------------------------------------------------------------------
        Rectangle
        {
            Layout.fillHeight: true
            Layout.fillWidth: true
            bottomLeftRadius: ThemeManager.innerRadiusPx
            bottomRightRadius: ThemeManager.innerRadiusPx
            color: ThemeManager.surface2
            border.color: ThemeManager.surface3
            border.width: ThemeManager.borderWidthPx

            //-------------------------------------------------------------------
            // Server Info Content
            //-------------------------------------------------------------------
            ColumnLayout
            {
                spacing: ThemeManager.contentSpacingPx
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx * 2

                //-------------------------------------------------------------------
                // Server Name
                //-------------------------------------------------------------------
                StyledText
                {
                    font.pixelSize: 18
                    text: server.name
                    color: ThemeManager.contrast

                    Layout.fillWidth: true
                    elide: Text.ElideRight
                }

                //-------------------------------------------------------------------
                // Server Version/Flavor + Status
                //-------------------------------------------------------------------
                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: ThemeManager.contentSpacingPx

                    //-------------------------------------------------------------------
                    // Version/Flavor Text
                    //-------------------------------------------------------------------
                    StyledText
                    {
                        text: server.flavorInfo.flavorString + " / " + server.versionInfo.version
                        color: ThemeManager.contrastDull
                        Layout.alignment: Qt.AlignBottom

                        Layout.fillWidth: true
                        elide: Text.ElideRight
                    }

                    HorizontalSpacer {}

                    //-------------------------------------------------------------------
                    // Status
                    //-------------------------------------------------------------------
                    ServerStatusPill
                    {
                        Layout.alignment: Qt.AlignRight
                        status: server.status
                    }
                }
            }
        }
    }

    //-------------------------------------------------------------------
    // Outline Overlay
    //-------------------------------------------------------------------
    Rectangle
    {
        anchors.fill: parent
        border.width:ThemeManager.borderWidthPx
        radius: ThemeManager.innerRadiusPx
        border.color: hoverHandler.hovered ? ThemeManager.primary0 : "transparent"
        color: "transparent"

        Behavior on border.color { ColorAnimation { duration: ThemeManager.transitionTime } }
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal clicked(string id)

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    required property int size

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _stoppable: server.status === Server.RUNNING
                                       || server.status === Server.STARTING
                                       || server.status === Server.STOPPING
    readonly property bool _startable: server.status === Server.STOPPED
}
