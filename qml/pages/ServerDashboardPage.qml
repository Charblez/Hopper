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

    readonly property color _gradPrimary: root.server.iconPrimaryColor.valid
                                          ? root.server.iconPrimaryColor
                                          : ThemeManager.primary0
    readonly property color _gradSecondary: root.server.iconSecondaryColor.valid
                                            ? root.server.iconSecondaryColor
                                            : ThemeManager.primary1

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
            //Info section: 104px icon + 16px top/bottom/left margins = exact equal spacing on all 3 sides
            //Tab bar section sits below it inside the same card, so the gradient runs behind the switcher
            readonly property int infoHeight: 136
            readonly property int tabBarHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx
            implicitHeight: infoHeight + tabBarHeight

            Item /* Icon-extracted gradient background, clipped to rounded corners */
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

                Rectangle /* Horizontal ambient wash from extracted icon colors */
                {
                    anchors.fill: parent
                    gradient: Gradient
                    {
                        orientation: Gradient.Horizontal
                        GradientStop
                        {
                            position: 0.0
                            color: Qt.rgba(root._gradPrimary.r, root._gradPrimary.g, root._gradPrimary.b, 0.24)
                        }
                        GradientStop
                        {
                            position: 0.45
                            color: Qt.rgba(root._gradPrimary.r, root._gradPrimary.g, root._gradPrimary.b, 0.11)
                        }
                        GradientStop
                        {
                            position: 1.0
                            color: Qt.rgba(root._gradSecondary.r, root._gradSecondary.g, root._gradSecondary.b, 0.26)
                        }
                    }
                }

                Rectangle /* Subtle vertical sheen for depth */
                {
                    anchors.fill: parent
                    gradient: Gradient
                    {
                        GradientStop { position: 0.0; color: Qt.rgba(1, 1, 1, 0.04) }
                        GradientStop { position: 1.0; color: Qt.rgba(0, 0, 0, 0.16) }
                    }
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

            Rectangle /* Border above the gradient */
            {
                anchors.fill: parent
                radius: header.radius
                color: "transparent"
                border.color: header.border.color
                border.width: header.border.width
            }

            StyledRowLayout
            {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: 16
                height: header.infoHeight - 32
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
                            Layout.maximumWidth: Math.max(120, header.width - 340)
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
                            color: root.shareAddressPublic ? ThemeManager.goodFill : ThemeManager.surface2

                            StyledText
                            {
                                id: addrBadgeText
                                anchors.centerIn: parent
                                text: root.shareAddressPublic ? qsTr("Public") : qsTr("LAN")
                                font.pixelSize: 12
                                color: root.shareAddressPublic ? ThemeManager.good : ThemeManager.contrastDull
                            }
                        }

                        StyledText
                        {
                            text: root.shareAddress.length ? root.shareAddress : qsTr("Address unavailable")
                            font.family: root.shareAddress.length ? ThemeManager.monoFont : ThemeManager.font
                            font.pixelSize: 13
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
                height: header.tabBarHeight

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
                            checked: tabStack.currentIndex === index
                            ButtonGroup.group: tabGroup
                            onClicked: tabStack.currentIndex = index
                        }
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

                //General, Console, Properties and Mods share the same centred 1040px column; other tabs stay comfortably centered
                readonly property real sideInset: (root._tabs[tabStack.currentIndex] && root._tabs[tabStack.currentIndex].wide)
                                                  ? Math.max(0, (parent.width - 1040) / 2)
                                                  : Math.max(0, Math.min(100, (parent.width - 640) / 2))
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

    //Mods or Plugins only for flavors that load add-ons; built here so the
    //tab buttons and the stack share the same indices
    readonly property string _contentDir: root.server.flavorInfo.contentDirName
    readonly property var _tabs:
    {
        let tabs = [
            { name: qsTr("General"), icon: "../../rsc/icons/home.svg", component: generalTab, wide: true },
            { name: qsTr("Console"), icon: "../../rsc/icons/terminal.svg", component: consoleTab, wide: true },
            { name: qsTr("Properties"), icon: "../../rsc/icons/sliders.svg", component: propertiesTab, wide: true },
            { name: qsTr("Files"), icon: "../../rsc/icons/folder.svg", component: filesTab, wide: false }
        ]
        if(_contentDir.length > 0)
        {
            tabs.push({ name: _contentDir === "plugins" ? qsTr("Plugins") : qsTr("Mods"),
                        icon: "../../rsc/icons/puzzle.svg", component: modsTab, wide: true })
        }
        return tabs
    }

    Component { id: generalTab; ServerInfoTab { server: root.server } }
    Component { id: consoleTab; ServerConsoleTab { server: root.server } }
    Component { id: propertiesTab; ServerPropertiesTab { server: root.server } }
    Component { id: filesTab; ServerFilesTab { server: root.server } }
    Component { id: modsTab; ServerModsTab { server: root.server } }
}
