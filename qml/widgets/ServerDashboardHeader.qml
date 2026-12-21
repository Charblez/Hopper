//---------------------------------------------------------------------------
// Filename: ServerDashboardHeader.qml
// Author: Charles Bassani
// Description: Dashboard header with the server's identity, address, controls
//              and the tab switcher
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property var tabs: []            //Objects with a name and an icon
    property int currentIndex: 0

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //Info section: 104px icon + 16px top/bottom/left margins = exact equal spacing on all 3 sides
    //Tab bar section sits below it inside the same card, so the gradient runs behind the switcher
    readonly property int _infoHeight: 136
    readonly property int _tabBarHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal tabSelected(int index)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: _infoHeight + _tabBarHeight

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerShareAddress
    {
        id: shareAddress
        server: root.server
    }

    ServerIconGradient
    {
        anchors.fill: parent
        server: root.server
        radius: root.radius
    }

    Rectangle /* Border above the gradient */
    {
        anchors.fill: parent
        radius: root.radius
        color: "transparent"
        border.color: root.border.color
        border.width: root.border.width
    }

    StyledRowLayout
    {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: 16
        height: root._infoHeight - 32
        spacing: 18

        ServerIcon
        {
            Layout.preferredWidth: 104
            Layout.preferredHeight: 104
            Layout.alignment: Qt.AlignVCenter
            radius: ThemeManager.outerRadiusPx
            source: root.server.iconPath
            serverName: root.server.name
            font.pixelSize: 28
            borderWidth: 2
        }

        StyledColumnLayout /* Equally spaced title, flavor/version, and address */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 2
            Layout.bottomMargin: 2
            spacing: 0

            StyledRowLayout /* Name & Favorite */
            {
                Layout.fillWidth: true
                spacing: 8

                StyledText
                {
                    Layout.maximumWidth: Math.max(120, root.width - 340)
                    text: root.server.name
                    font.pixelSize: 26
                    font.weight: Font.DemiBold
                }

                StyledCheckBox /* Favorite Toggle */
                {
                    implicitWidth: 28
                    implicitHeight: 28
                    iconSource: "../../rsc/icons/star.svg"
                    iconSize: 18
                    backgroundColor: "transparent"
                    backgroundColorHovered: ThemeManager.surface2
                    backgroundColorChecked: "transparent"
                    borderWidth: 0
                    iconColor: checked ? ThemeManager.warning : ThemeManager.contrastDull
                    iconColorHovered: checked ? ThemeManager.warning : ThemeManager.contrast
                    checked: root.server.favorited
                    onClicked:
                    {
                        root.server.favorited = checked
                        ServerManager.updateServerMetadata(root.server.id)
                    }

                    StyledToolTip
                    {
                        visible: parent.hovered
                        text: root.server.favorited ? qsTr("Remove from favorites") : qsTr("Add to favorites")
                    }
                }

                HorizontalSpacer {}
            }

            VerticalSpacer {}

            StyledText /* Flavor & Version */
            {
                readonly property FlavorInfo flavorInfo: root.server.flavorInfo
                readonly property string detail: flavorInfo.build > 0 ? qsTr("build %1").arg(flavorInfo.build)
                                                 : flavorInfo.loader.length > 0 ? flavorInfo.loader : ""
                text: [flavorInfo.flavorString, root.server.versionInfo.version, detail]
                      .filter(part => part.length > 0).join("  •  ")
                color: ThemeManager.contrastDull
            }

            VerticalSpacer {}

            StyledRowLayout /* Address */
            {
                spacing: 8

                Rectangle
                {
                    implicitWidth: addrBadgeText.implicitWidth + 14
                    implicitHeight: 22
                    radius: 7
                    color: shareAddress.isPublic ? ThemeManager.goodFill : ThemeManager.surface2

                    StyledText
                    {
                        id: addrBadgeText
                        anchors.centerIn: parent
                        text: shareAddress.isPublic ? qsTr("Public") : qsTr("LAN")
                        font.pixelSize: 12
                        color: shareAddress.isPublic ? ThemeManager.good : ThemeManager.contrastDull
                    }
                }

                StyledText
                {
                    text: shareAddress.address.length ? shareAddress.address : qsTr("Address unavailable")
                    font.family: shareAddress.address.length ? ThemeManager.monoFont : ThemeManager.font
                    font.pixelSize: 13
                    color: shareAddress.address.length ? ThemeManager.contrast : ThemeManager.contrastDull
                }

                StyledButton
                {
                    implicitWidth: 26
                    implicitHeight: 26
                    radius: 8
                    secondary: true
                    enabled: shareAddress.address.length > 0
                    iconSize: 14
                    iconSource: shareAddress.copied ? "../../rsc/icons/check.svg" : "../../rsc/icons/copy.svg"
                    StyledToolTip
                    {
                        visible: parent.hovered
                        text: shareAddress.copied ? qsTr("Copied") : qsTr("Copy address")
                    }
                    onClicked: shareAddress.copy()
                }
            }
        }

        StyledColumnLayout /* Start/Stop & Status */
        {
            Layout.alignment: Qt.AlignVCenter
            spacing: ThemeManager.contentSpacingPx

            StartStopButton
            {
                Layout.alignment: Qt.AlignHCenter
                implicitWidth: ThemeManager.fieldHeightPx * 1.75
                implicitHeight: implicitWidth
                stoppable: root.server.status === Server.RUNNING
                           || root.server.status === Server.STARTING
                           || root.server.status === Server.STOPPING
                startable: root.server.status === Server.STOPPED
                           || root.server.status === Server.CRASHED
                onStart: ServerManager.startServer(root.server.id)
                onStop: ServerManager.stopServer(root.server.id)
            }

            ServerStatusPill
            {
                Layout.alignment: Qt.AlignHCenter
                status: root.server.status
            }
        }
    }

    Item /* Tab switcher, merged into the header card */
    {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root._tabBarHeight

        StyledRowLayout
        {
            anchors.centerIn: parent
            ButtonGroup { id: tabGroup }
            Repeater
            {
                model: root.tabs
                TabSelectorRadioButton
                {
                    required property var modelData
                    required property int index
                    objectName: "dashboardTab" + modelData.name
                    text: modelData.name
                    iconSource: modelData.icon
                    iconSize: 16
                    //Translucent states so the header gradient shows through
                    backgroundColor: "transparent"
                    //Only the accent bar marks the selected tab; text brightens on hover
                    backgroundColorHovered: "transparent"
                    backgroundColorSelected: "transparent"
                    borderColor: "transparent"
                    borderColorHovered: "transparent"
                    borderColorSelected: "transparent"
                    checked: root.currentIndex === index
                    ButtonGroup.group: tabGroup
                    onClicked: root.tabSelected(index)
                }
            }
        }
    }
}
