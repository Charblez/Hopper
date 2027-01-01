//---------------------------------------------------------------------------
// Filename: ServerDashboardHeader.qml
// Author: Charles Bassani
// Description: Dashboard header with the server's identity, address, controls
//              and the tab switcher
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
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
    property bool iconHidden: false
    readonly property alias iconItem: serverIcon

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //104px icon + 16px top/bottom/left margins = exact equal spacing on all 3 sides.
    //Tabs sit inline in the bottom row when they fit; otherwise wrap underneath.
    readonly property int _padding: 16
    readonly property int _iconSize: 104
    readonly property int _infoHeight: _iconSize + _padding * 2
    readonly property int _bottomRowHeight: ThemeManager.fieldHeightPx
    readonly property int _controlsWidth: Math.max(startStopButton.implicitWidth, statusPill.implicitWidth)
    readonly property int _tabGap: 16
    readonly property real _tabLeftBound: infoRow.x + serverIcon.width + infoRow.spacing
                                          + addressRow.implicitWidth + _tabGap
    readonly property real _tabRightBound: root.width - _padding - _controlsWidth - _tabGap
    readonly property bool _inlineTabs: tabBar.implicitWidth <= (_tabRightBound - _tabLeftBound)

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal tabSelected(int index)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: _inlineTabs ? _infoHeight : _infoHeight + _bottomRowHeight + ThemeManager.contentSpacingPx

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
        id: infoRow
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.margins: root._padding
        height: root._iconSize
        spacing: 18

        ServerIcon
        {
            id: serverIcon
            Layout.preferredWidth: root._iconSize
            Layout.preferredHeight: root._iconSize
            Layout.alignment: Qt.AlignVCenter
            radius: ThemeManager.innerRadiusPx
            source: root.server.iconPath
            serverName: root.server.name
            borderWidth: 2
            asyncLoading: false
            opacity: root.iconHidden ? 0.0 : 1.0
        }

        StyledColumnLayout /* Title, flavor/version, and address aligned with the icon */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            StyledRowLayout /* Name & Favorite */
            {
                Layout.fillWidth: true
                spacing: 8

                StyledText
                {
                    Layout.maximumWidth: Math.max(120, root.width - 340)
                    text: root.server.name
                    font: ThemeManager.titleFont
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

            Item /* Matches the tab bar and status pill band so all three share a centerline */
            {
                Layout.fillWidth: true
                implicitHeight: root._bottomRowHeight

                StyledRowLayout /* Address */
                {
                    id: addressRow
                    anchors.left: parent.left
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: 8

                    Rectangle
                    {
                        readonly property bool forwarded: shareAddress.isPublic || root.server.portForwarded
                        implicitWidth: addrBadgeText.implicitWidth + 14
                        implicitHeight: 22
                        radius: 7
                        color: forwarded ? ThemeManager.goodFill : ThemeManager.surface2

                        StyledText
                        {
                            id: addrBadgeText
                            anchors.centerIn: parent
                            text: shareAddress.isPublic ? qsTr("Public")
                                  : root.server.portForwarded ? qsTr("Forwarded") : qsTr("LAN")
                            font: ThemeManager.captionFont
                            color: parent.forwarded ? ThemeManager.good : ThemeManager.contrastDull
                        }
                    }

                    StyledText
                    {
                        text: shareAddress.address.length ? shareAddress.address : qsTr("Address unavailable")
                        font: ThemeManager.bodyFont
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
        }

        StyledColumnLayout /* Start/Stop & Status */
        {
            Layout.fillWidth: false
            Layout.preferredWidth: root._controlsWidth
            Layout.maximumWidth: root._controlsWidth
            Layout.fillHeight: true
            spacing: 0

            StartStopButton
            {
                id: startStopButton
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

            VerticalSpacer {}

            Item
            {
                Layout.fillWidth: true
                implicitHeight: root._bottomRowHeight

                ServerStatusPill
                {
                    id: statusPill
                    anchors.centerIn: parent
                    status: root.server.status
                }
            }
        }
    }

    PageTabBar /* Inline with the address and status pill when there is room */
    {
        id: tabBar
        height: root._bottomRowHeight
        x: root._inlineTabs
           ? Math.max(root._tabLeftBound,
                      Math.min(root._tabRightBound - implicitWidth, (root.width - implicitWidth) / 2))
           : (root.width - implicitWidth) / 2
        y: root._inlineTabs
           ? root._padding + root._iconSize - height
           : root._infoHeight
        namePrefix: "dashboardTab"
        tabs: root.tabs
        currentIndex: root.currentIndex
        onTabSelected: (index) => root.tabSelected(index)
    }
}
