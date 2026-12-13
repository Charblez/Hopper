//---------------------------------------------------------------------------
// Filename: ServerDashboardPage.qml
// Description: Server dashboard
//---------------------------------------------------------------------------
import Hopper 1.0

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

Item
{
    id: root
    required property Server server

    property string shareAddress: ServerManager.serverAddress(server.id)
    property bool shareAddressPublic: ServerManager.serverAddressIsPublic(server.id)
    property bool copied: false

    Timer { id: copiedTimer; interval: 1800; onTriggered: root.copied = false }

    Connections
    {
        target: ServerManager
        function onServerNetworkChanged(id)
        {
            if(id !== root.server.id) return
            root.shareAddress = ServerManager.serverAddress(id)
            root.shareAddressPublic = ServerManager.serverAddressIsPublic(id)
        }
    }

    Rectangle { anchors.fill: parent; color: ThemeManager.surface0 }

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        ContainerRect /* Header */
        {
            id: header
            Layout.fillWidth: true
            implicitHeight: 154

            Item /* Decoration, clipped to the rounded corners */
            {
                anchors.fill: parent
                layer.enabled: true
                layer.effect: MultiEffect
                {
                    maskEnabled: true
                    maskSource: headerMask
                    maskThresholdMin: 0.5
                    maskSpreadAtMin: 1.0
                    autoPaddingEnabled: false
                }

                Rectangle
                {
                    width: parent.width * 0.46
                    height: parent.height * 2
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    rotation: -12
                    color: ThemeManager.primaryFill
                    opacity: 0.7
                }
                Rectangle
                {
                    width: 180
                    height: 180
                    radius: 90
                    anchors.right: parent.right
                    anchors.rightMargin: -70
                    anchors.top: parent.top
                    anchors.topMargin: -95
                    color: ThemeManager.primary0
                    opacity: 0.10
                }
            }

            Rectangle
            {
                id: headerMask
                anchors.fill: parent
                radius: header.radius
                visible: false
                layer.enabled: true
                layer.smooth: true
            }

            Rectangle /* Border above the decoration */
            {
                anchors.fill: parent
                radius: header.radius
                color: "transparent"
                border.color: header.border.color
                border.width: header.border.width
            }

            StyledRowLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx * 2
                spacing: ThemeManager.contentSpacingPx * 2

                ServerIcon
                {
                    Layout.preferredWidth: 104
                    Layout.preferredHeight: 104
                    radius: ThemeManager.outerRadiusPx
                    source: root.server.iconPath
                    serverName: root.server.name
                    font.pixelSize: 28
                    borderWidth: 2
                }

                StyledColumnLayout
                {
                    Layout.fillWidth: true
                    spacing: 4

                    StyledText /* Name */
                    {
                        Layout.fillWidth: true
                        text: root.server.name
                        font.pixelSize: 27
                        font.weight: Font.DemiBold
                    }

                    StyledText /* Flavor & Version */
                    {
                        readonly property FlavorInfo flavorInfo: root.server.flavorInfo
                        readonly property string detail: flavorInfo.build > 0 ? qsTr("build %1").arg(flavorInfo.build)
                                                         : flavorInfo.loader.length > 0 ? flavorInfo.loader : ""
                        text: [flavorInfo.flavorString, root.server.versionInfo.version, detail]
                              .filter(part => part.length > 0).join("  •  ")
                        color: ThemeManager.contrastDull
                    }

                    StyledRowLayout /* Address */
                    {
                        spacing: 6

                        StyledText
                        {
                            text: root.shareAddressPublic ? qsTr("Public") : qsTr("LAN")
                            color: root.shareAddressPublic ? ThemeManager.good : ThemeManager.contrastDull
                        }

                        StyledText
                        {
                            text: root.shareAddress.length ? root.shareAddress : qsTr("Address unavailable")
                            color: root.shareAddress.length ? ThemeManager.contrast : ThemeManager.contrastDull
                        }

                        StyledButton
                        {
                            implicitWidth: 26
                            implicitHeight: 26
                            radius: 8
                            secondary: true
                            enabled: root.shareAddress.length > 0
                            iconSize: 14
                            iconSource: root.copied ? "../../rsc/icons/check.svg" : "../../rsc/icons/copy.svg"
                            StyledToolTip
                            {
                                visible: parent.hovered
                                text: root.copied ? qsTr("Copied") : qsTr("Copy address")
                            }
                            onClicked:
                            {
                                root.copied = ServerManager.copyServerAddress(root.server.id)
                                if(root.copied) copiedTimer.restart()
                            }
                        }
                    }
                }

                StyledColumnLayout /* Start/Stop & Status */
                {
                    spacing: ThemeManager.contentSpacingPx

                    StartStopButton
                    {
                        Layout.alignment: Qt.AlignHCenter
                        implicitWidth: ThemeManager.fieldHeightPx * 1.8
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
        }

        ContainerRect
        {
            Layout.fillWidth: true
            implicitHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx
            StyledRowLayout
            {
                anchors.centerIn: parent
                ButtonGroup { id: tabGroup }
                Repeater
                {
                    model: root._tabs
                    TabSelectorRadioButton
                    {
                        required property var modelData
                        required property int index
                        objectName: "dashboardTab" + modelData.name
                        text: modelData.name
                        checked: tabStack.currentIndex === index
                        ButtonGroup.group: tabGroup
                        onClicked: tabStack.currentIndex = index
                    }
                }
            }
        }

        //Cards sit straight on the page; the tab bar says where you are
        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            //Tabs load on first visit and stay alive, keeping drafts and scroll positions
            StackLayout
            {
                id: tabStack
                objectName: "dashboardTabStack"
                anchors.fill: parent

                //A centered column reads as page content under the fixed header
                readonly property real sideInset: Math.max(0, Math.min(100, (parent.width - 640) / 2))
                anchors.leftMargin: sideInset
                anchors.rightMargin: sideInset

                Repeater
                {
                    model: root._tabs
                    Loader
                    {
                        id: tabLoader
                        required property var modelData
                        required property int index
                        active: false
                        sourceComponent: modelData.component

                        //Load on first visit, then stay loaded
                        function activateIfCurrent() { if(tabStack.currentIndex === index) active = true }
                        Component.onCompleted: activateIfCurrent()
                        Connections
                        {
                            target: tabStack
                            function onCurrentIndexChanged() { tabLoader.activateIfCurrent() }
                        }
                    }
                }
            }
        }
    }

    readonly property var _tabs: [
        { name: qsTr("General"), component: generalTab },
        { name: qsTr("Console"), component: consoleTab },
        { name: qsTr("Properties"), component: propertiesTab },
        { name: qsTr("Files"), component: filesTab },
        { name: qsTr("Logs"), component: logsTab }
    ]

    Component { id: generalTab; ServerInfoTab { server: root.server } }
    Component { id: consoleTab; ServerConsoleTab { server: root.server } }
    Component { id: propertiesTab; ServerPropertiesTab { server: root.server } }
    Component { id: filesTab; ServerFilesTab { server: root.server } }
    Component { id: logsTab; ServerLogsTab { server: root.server } }
}
