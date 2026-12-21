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
                text: "Home"
                font: ThemeManager.titleFont
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            StyledButton /* New Server Button */
            {
                text: "New Server"
                enabled: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                radius: ThemeManager.outerRadiusPx

                onClicked: newServerPopup.open()
            }
        }

        StyledText /* Subtext */
        {
            text: "Manage your local Minecraft servers"
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        ContainerRect /* Server List Background */
        {
            id: serverDisplay
            Layout.fillHeight: true
            Layout.fillWidth: true

            StyledText /* No Servers Text */
            {
                text: "No Servers Found"
                visible: ServerManager.totalServers === 0
                anchors.centerIn: serverDisplay
                color: ThemeManager.contrastDull
                font: ThemeManager.headingFont
            }

            StyledColumnLayout /* Server List Content */
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx

                StyledRowLayout
                {
                    Layout.fillWidth: true

                    StyledTextField /* Server Searchbar */
                    {
                        id: searchBarTF
                        iconSourceEmpty: "../../rsc/icons/search.svg"
                        Layout.fillWidth: true

                        placeholderText: "Search servers"
                    }

                    StyledButton /* Server Card Button */
                    {
                        Layout.preferredWidth: height
                        secondary: true
                        iconSource: "../../rsc/icons/tune.svg"
                        iconSize: 20

                        onClicked: homePageSortPopup.visible ? homePageSortPopup.close() : homePageSortPopup.open()
                    }

                    StyledText /* Server Count Text */
                    {
                        text: ServerManager.totalServers + (ServerManager.totalServers === 1 ? " server" : " servers")
                        color: ThemeManager.contrastDull
                    }
                }

                Separator {}

                GridView /* Server Card View */
                {
                    id: serverGridView

                    readonly property int columns: Math.floor((parent.width + ThemeManager.contentSpacingPx) / cellWidth)
                    readonly property int cardWidth: root._homePageSettings.cardSize

                    clip: true
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: columns * cellWidth
                    Layout.fillHeight: true

                    cellWidth: cardWidth + ThemeManager.contentSpacingPx
                    cellHeight: cardWidth + ThemeManager.contentSpacingPx + 100

                    /* Sort & Filter Model */
                    ServerListProxyModel
                    {
                        id: serverFilterModel
                        sourceModel: ServerManager.serverListModel
                        filterText: searchBarTF.text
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

                    Behavior on Layout.preferredWidth { StyledNumberAnimation {} }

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
}
