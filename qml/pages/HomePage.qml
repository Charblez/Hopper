//---------------------------------------------------------------------------
// Filename: HomePage.qml
// Author: Charles Bassani
// Description: Home page for hopper dashboard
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
    NewServerPopup
    {
        id: newServerPopup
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

        RowLayout /* Home Text + New Server Button */
        {
            Layout.fillWidth: true

            StyledText /* Home Text */
            {
                text: qsTr("Home")
                font: ThemeManager.titleFont
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            StyledButton /* New Server Button */
            {
                text: qsTr("New Server")
                enabled: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                radius: ThemeManager.outerRadiusPx

                onClicked: newServerPopup.open()
            }
        }

        StyledText /* Subtext */
        {
            text: qsTr("Manage your local Minecraft servers")
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        PageToolbar
        {
            id: toolbar
            placeholderText: qsTr("Search servers")
            resultText: ServerManager.totalServers === 1 ? qsTr("1 server")
                                                         : qsTr("%1 servers").arg(ServerManager.totalServers)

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
            id: serverDisplay
            Layout.fillHeight: true
            Layout.fillWidth: true

            StyledText /* No Servers Text */
            {
                visible: serverGridView.count === 0
                anchors.centerIn: parent
                color: ThemeManager.contrastDull
                font: ThemeManager.subheadingFont
                text: ServerManager.totalServers === 0 ? qsTr("No servers yet")
                                                       : qsTr("No matching servers")
            }

            GridView /* Server Card View */
            {
                id: serverGridView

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
                    id: serverFilterModel
                    sourceModel: ServerManager.serverListModel
                    filterText: toolbar.text
                    hideUnfavorited: false
                }

                model: serverFilterModel

                delegate: ServerCard
                {
                    required property Server modelData

                    server: modelData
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
                        if(modelData.status === Server.PENDING_EULA)
                        {
                            signEulaPopup.setId(id)
                            return
                        }

                        ApplicationWindow.window.sideBar.openServerDashboard(modelData)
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
                    onTapped: serverGridView.forceActiveFocus()
                }
            }
        }
    }
}
