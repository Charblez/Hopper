//---------------------------------------------------------------------------
// Filename: ServerNetworkCard.qml
// Author: Charles Bassani
// Description: Port, online mode, UPnP forwarding and share address
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
DashboardCard
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    required property ServerPropertiesModel propertiesModel
    property bool wide: false     //Side by side with another card

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _upnpMapped: ServerManager.isUpnpMapped(server.id)
    property bool _upnpBusy: ServerManager.isUpnpBusy(server.id)

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ServerManager
        function onServerNetworkChanged(id)
        {
            if(id !== root.server.id) return
            root._upnpMapped = ServerManager.isUpnpMapped(id)
            root._upnpBusy = ServerManager.isUpnpBusy(id)
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    title: qsTr("Network & access")
    titlePixelSize: 16
    iconSource: "../../rsc/icons/globe.svg"

    headerContent: [
        HorizontalSpacer {},

        Rectangle
        {
            implicitWidth: upnpBadge.implicitWidth + 16
            implicitHeight: 22
            radius: 11
            color: root._upnpMapped ? ThemeManager.goodFill : ThemeManager.surface2

            StyledText
            {
                id: upnpBadge
                anchors.centerIn: parent
                font.pixelSize: 11
                text: root._upnpMapped ? qsTr("Port Forwarded") : qsTr("LAN Only")
                color: root._upnpMapped ? ThemeManager.good : ThemeManager.contrastDull
            }
        }
    ]

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerShareAddress
    {
        id: shareAddress
        server: root.server
    }

    GridLayout /* Flat Icon Stats matching Overview */
    {
        Layout.fillWidth: true
        columns: 2
        columnSpacing: ThemeManager.contentSpacingPx * 2
        rowSpacing: ThemeManager.contentSpacingPx

        StatItem
        {
            readonly property int port: ServerManager.serverPort(root.server.id)
            iconSource: "../../rsc/icons/plug.svg"
            label: qsTr("Port")
            value: port > 0 ? String(port) : "—"
            monospace: port > 0
        }

        StatItem
        {
            readonly property bool offlineMode: root.propertiesModel.count > 0
                                                && root.propertiesModel.value("online-mode") === "false"
            iconSource: "../../rsc/icons/lock.svg"
            iconColor: root.propertiesModel.count > 0
                       ? (offlineMode ? ThemeManager.warning : ThemeManager.good)
                       : ThemeManager.contrastDull
            label: qsTr("Online mode")
            value: root.propertiesModel.count > 0
                   ? (offlineMode ? qsTr("Offline") : qsTr("Verified"))
                   : "—"
            valueColor: root.propertiesModel.count > 0
                        ? (offlineMode ? ThemeManager.warning : ThemeManager.good)
                        : ThemeManager.contrastDull
        }
    }

    Separator {}

    StyledColumnLayout /* Auto Port Forward Action */
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledButton
        {
            Layout.fillWidth: true
            iconSize: 16
            iconSource: "../../rsc/icons/globe.svg"
            text: root._upnpBusy ? qsTr("Working…")
                  : root._upnpMapped ? qsTr("Disable Port Forward") : qsTr("Auto Port Forward")
            enabled: !root._upnpBusy && ServerManager.serverPort(root.server.id) > 0
            secondary: root._upnpMapped
            onClicked:
            {
                if(root._upnpMapped) ServerManager.removeUpnpRule(root.server.id)
                else ServerManager.addUpnpRule(root.server.id)
            }

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Lets players outside your network join (UPnP)")
            }
        }
    }

    VerticalSpacer { visible: root.wide }

    Separator {}

    StyledRowLayout /* Flat Share Address Row */
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledColumnLayout
        {
            Layout.fillWidth: true
            spacing: 1

            StyledText
            {
                text: qsTr("Address")
                font.pixelSize: 11
                color: ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                font.family: shareAddress.address.length > 0 ? ThemeManager.monoFont : ThemeManager.font
                font.pixelSize: 14
                font.weight: Font.DemiBold
                text: shareAddress.address.length > 0 ? shareAddress.address : qsTr("Unavailable")
                color: shareAddress.address.length > 0 ? ThemeManager.contrast : ThemeManager.contrastDull
            }
        }

        StyledButton
        {
            implicitWidth: ThemeManager.fieldHeightPx
            secondary: true
            enabled: shareAddress.address.length > 0
            iconSize: 16
            iconSource: shareAddress.copied ? "../../rsc/icons/check.svg" : "../../rsc/icons/copy.svg"
            contentColor: shareAddress.copied ? ThemeManager.good : ThemeManager.contrast
            contentColorHovered: contentColor
            onClicked: shareAddress.copy()

            StyledToolTip
            {
                visible: parent.hovered || shareAddress.copied
                text: shareAddress.copied ? qsTr("Copied") : qsTr("Copy address")
            }
        }
    }
}
