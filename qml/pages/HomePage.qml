//---------------------------------------------------------------------------
// Filename: HomePage.qml
// Author: Charles Bassani
// Description: Lists the servers or the clients, as the side bar's switcher
//              chose
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property HomePageSettings _homePageSettings: SettingsManager.homePageSettings
    readonly property bool _clients: SettingsManager.appSettings.showClients
    readonly property int _total: _clients ? ClientManager.totalClients : ServerManager.totalServers

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ServerManager

        function onPendingEULASignage(id)
        {
            signEulaPopup.setId(id)
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    NewInstancePopup
    {
        id: newInstancePopup
        forClient: root._clients
    }

    SignEulaPopup
    {
        id: signEulaPopup
    }

    HomePageSortPopup
    {
        id: homePageSortPopup
    }

    Rectangle /* Background */
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    ActiveFocusCatcher {}

    StyledColumnLayout /* Main Content Area */
    {
        anchors.fill: parent
        anchors.margins: 12

        RowLayout /* Home Text + New Button */
        {
            Layout.fillWidth: true

            StyledText /* Home Text */
            {
                text: qsTr("Home")
                font: ThemeManager.titleFont
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            StyledButton /* New Button */
            {
                objectName: "newInstanceButton"
                text: root._clients ? qsTr("New Client") : qsTr("New Server")
                enabled: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                radius: ThemeManager.outerRadiusPx

                onClicked: newInstancePopup.open()
            }
        }

        StyledText /* Subtext */
        {
            text: root._clients ? qsTr("Play Minecraft, each client with its own version and mods")
                                : qsTr("Manage your local Minecraft servers")
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        PageToolbar
        {
            id: toolbar
            placeholderText: root._clients ? qsTr("Search clients") : qsTr("Search servers")
            resultText: root._clients ? (root._total === 1 ? qsTr("1 client") : qsTr("%1 clients").arg(root._total))
                                      : (root._total === 1 ? qsTr("1 server") : qsTr("%1 servers").arg(root._total))

            StyledButton /* Sort & Card Size */
            {
                implicitWidth: height
                secondary: true
                backgroundColor: ThemeManager.surface1
                backgroundColorHovered: ThemeManager.surface2
                borderColor: ThemeManager.surface2
                iconSource: "../../rsc/icons/tune.svg"
                iconSize: 18

                onClicked: homePageSortPopup.visible ? homePageSortPopup.close() : homePageSortPopup.open()

                StyledToolTip
                {
                    visible: parent.hovered
                    text: qsTr("Sort and card size")
                }
            }
        }

        Item
        {
            id: instanceDisplay
            Layout.fillHeight: true
            Layout.fillWidth: true

            StyledText /* Empty Text */
            {
                visible: gridView.count === 0
                anchors.centerIn: parent
                color: ThemeManager.contrastDull
                font: ThemeManager.subheadingFont
                text: root._clients ? (root._total === 0 ? qsTr("No clients yet") : qsTr("No matching clients"))
                                    : (root._total === 0 ? qsTr("No servers yet") : qsTr("No matching servers"))
            }

            GridView /* Card View */
            {
                id: gridView
                objectName: "instanceGrid"

                readonly property int columns: Math.floor((parent.width + ThemeManager.contentSpacingPx) / cellWidth)
                readonly property int cardWidth: root._homePageSettings.cardSize

                clip: true
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                width: columns * cellWidth

                cellWidth: cardWidth + ThemeManager.contentSpacingPx
                cellHeight: cardWidth + ThemeManager.contentSpacingPx + 100

                /* Sort & Filter Model */
                GameInstanceListProxyModel
                {
                    id: filterModel
                    sourceModel: root._clients ? ClientManager.clientListModel : ServerManager.serverListModel
                    filterText: toolbar.text
                    hideUnfavorited: false
                }

                model: filterModel

                delegate: InstanceCard
                {
                    required property GameInstance modelData

                    instance: modelData
                    size: root._homePageSettings.cardSize
                    opacity: 0

                    SequentialAnimation on opacity
                    {
                        running: true
                        PauseAnimation { duration: ThemeManager.transitionTime }
                        StyledNumberAnimation { to: 1.0 }
                    }

                    onClicked: (id) =>
                    {
                        if(!modelData.isClient && modelData.status === Server.PENDING_EULA)
                        {
                            signEulaPopup.setId(id)
                            return
                        }

                        ApplicationWindow.window.sideBar.openInstance(modelData)
                    }
                }

                /* Card Transitions */
                remove: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
                addDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }
                removeDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }
                move: Transition { StyledNumberAnimation { properties: "x,y" } }
                moveDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }

                /* Focus Catcher */
                TapHandler
                {
                    onTapped: gridView.forceActiveFocus()
                }
            }
        }
    }
}
