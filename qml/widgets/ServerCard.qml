//---------------------------------------------------------------------------
// Filename: ServerCard.qml
// Author: Charles Bassani
// Description: Widget for displaying server information on home page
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
        onClicked: root.clicked(root.server.id)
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
            source: root.server.iconPath
            topLeftRadius: ThemeManager.innerRadiusPx
            topRightRadius: ThemeManager.innerRadiusPx
            radius: 0
            serverName: root.server.name

            blur: (hoverHandler.hovered && root._startable) || root._stoppable
            zoom: (hoverHandler.hovered && root._startable) || root._stoppable

            //-------------------------------------------------------------------
            // Start/Stop Button
            //-------------------------------------------------------------------
            StartStopButton
            {
                startable: root._startable
                stoppable: root._stoppable

                anchors.centerIn: parent
                implicitWidth: ThemeManager.fieldHeightPx * 1.75
                implicitHeight: implicitWidth
                opacity: (hoverHandler.hovered && root._startable) || root._stoppable ? 1.0 : 0.0

                onStart: ServerManager.startServer(root.server.id)
                onStop: ServerManager.stopServer(root.server.id)
            }

            StyledCheckBox
            {
                iconSource: "../../rsc/icons/star.svg"
                iconSize: 24
                backgroundColor: "transparent"
                backgroundColorHovered: "transparent"
                backgroundColorChecked: "transparent"

                borderWidth: 0

                iconColor: checked ? ThemeManager.warning
                           : hoverHandler.hovered ? ThemeManager.contrastDull : "transparent"
                iconColorHovered: iconColor

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: ThemeManager.contentSpacingPx

                checked: root.server.favorited
                onClicked:
                {
                    root.server.favorited = checked
                    ServerManager.updateServerMetadata(root.server.id)
                }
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
            StyledColumnLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx * 2

                //-------------------------------------------------------------------
                // Server Name
                //-------------------------------------------------------------------
                StyledText
                {
                    font: ThemeManager.headingFont
                    text: root.server.name
                    Layout.fillWidth: true
                }

                //-------------------------------------------------------------------
                // Server Version/Flavor + Status
                //-------------------------------------------------------------------
                StyledRowLayout
                {
                    Layout.fillWidth: true

                    //-------------------------------------------------------------------
                    // Version/Flavor Text
                    //-------------------------------------------------------------------
                    StyledText
                    {
                        //Installers can take minutes, so show what they're doing
                        readonly property bool showProgress: root.server.status === Server.GENERATING
                                                             && root.server.statusMessage.length > 0
                        text: showProgress ? root.server.statusMessage
                                           : root.server.flavorInfo.flavorString + " / " + root.server.versionInfo.version
                        color: ThemeManager.contrastDull
                        Layout.alignment: Qt.AlignBottom
                        Layout.fillWidth: true
                    }

                    HorizontalSpacer {}

                    //-------------------------------------------------------------------
                    // Status
                    //-------------------------------------------------------------------
                    ServerStatusPill
                    {
                        Layout.alignment: Qt.AlignRight
                        status: root.server.status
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
    // Aliases
    //-----------------------------------------------------------------------
    readonly property alias iconItem: icon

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
    readonly property bool _startable: server.status === Server.STOPPED || server.status === Server.CRASHED
}
