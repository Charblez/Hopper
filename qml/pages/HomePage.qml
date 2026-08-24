//---------------------------------------------------------------------------
// Filename: HomePage.qml
// Author: Charles Bassani
// Description: Home page for hopper dashboard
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

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------

    //-------------------------------------------------------------------
    // Background
    //-------------------------------------------------------------------
    Rectangle
    {
        anchors.fill: parent
        color: ThemeManager.surface0
    }

    ActiveFocusCatcher {}

    //-------------------------------------------------------------------
    // Main Content
    //-------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 12

        //-------------------------------------------------------------------
        // Home Text + New Server Button
        //-------------------------------------------------------------------
        RowLayout
        {
            Layout.fillWidth: true

            StyledText
            {
                text: "Home"
                font.pixelSize: 26
                Layout.alignment: Qt.AlignLeft | Qt.AlignTop
            }

            HorizontalSpacer {}

            StyledButton
            {
                enabled: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
                text: "New Server"
                Layout.alignment: Qt.AlignRight | Qt.AlignTop
                radius: ThemeManager.outerRadiusPx

                onClicked: newServerPopup.open()
            }
        }

        //-------------------------------------------------------------------
        // Tip Text
        //-------------------------------------------------------------------
        StyledText
        {
            text: "Manage your local Minecraft servers"
            color: ThemeManager.contrastDull
            Layout.alignment: Qt.AlignLeft | Qt.AlignTop
        }

        //-------------------------------------------------------------------
        // Server Display Background
        //-------------------------------------------------------------------
        Rectangle
        {
            id: serverDisplay
            Layout.fillHeight: true
            Layout.fillWidth: true
            color: ThemeManager.surface1
            radius: ThemeManager.outerRadiusPx
            border.width: ThemeManager.borderWidthPx
            border.color: ThemeManager.surface2

            //-------------------------------------------------------------------
            // No Servers Text
            //-------------------------------------------------------------------
            StyledText
            {
                text: "No Servers Found"
                visible: ServerManager.totalServers === 0
                anchors.centerIn: serverDisplay
                color: ThemeManager.contrastDull
                font.pixelSize: 20
            }

            //-------------------------------------------------------------------
            // Server Content
            //-------------------------------------------------------------------
            ColumnLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx
                spacing: ThemeManager.contentSpacingPx

                //-------------------------------------------------------------------
                // Searchbar + Sort/Filter Button + Server Count
                //-------------------------------------------------------------------
                RowLayout
                {
                    Layout.fillWidth: true
                    spacing: ThemeManager.contentSpacingPx

                    //-------------------------------------------------------------------
                    // Searchbar
                    //-------------------------------------------------------------------
                    StyledTextField
                    {
                        id: searchBarTF
                        iconSourceEmpty: "../../rsc/icons/search.svg"
                        Layout.fillWidth: true

                        placeholderText: "Search servers"
                    }

                    //-------------------------------------------------------------------
                    // Sort/Filter Button
                    //-------------------------------------------------------------------
                    StyledButton
                    {
                        Layout.preferredWidth: height

                        secondary: true

                        iconSource: "../../rsc/icons/tune.svg"
                        iconSize: 20

                        onClicked: homePageSortPopup.visible ? homePageSortPopup.close() : homePageSortPopup.open()
                    }

                    //-------------------------------------------------------------------
                    // Server Count
                    //-------------------------------------------------------------------
                    Text
                    {
                        text: ServerManager.totalServers + (ServerManager.totalServers === 1 ? " server" : " servers")
                        color: ThemeManager.contrastDull
                        font.family: ThemeManager.font
                        font.weight: Font.DemiBold
                    }
                }

                //-------------------------------------------------------------------
                // Separator
                //-------------------------------------------------------------------
                Rectangle
                {
                    Layout.fillWidth: true
                    height: 2
                    color: ThemeManager.surface2
                }

                //-------------------------------------------------------------------
                // Server Card View
                //-------------------------------------------------------------------
                GridView
                {
                    id: serverGridView

                    readonly property int columns: Math.floor((parent.width + ThemeManager.contentSpacingPx) / cellWidth)
                    readonly property int cardWidth: _homePageSettings.cardSize

                    clip: true
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: columns * cellWidth
                    Layout.fillHeight: true

                    cellWidth: cardWidth + ThemeManager.contentSpacingPx
                    cellHeight: cardWidth + ThemeManager.contentSpacingPx + 100

                    model: serverFilterModel
                    delegate: ServerCard
                    {
                        required property Server modelData

                        server: modelData
                        size: _homePageSettings.cardSize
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

                    //-------------------------------------------------------------------
                    // Card Transitions
                    //-------------------------------------------------------------------
                    remove: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
                    addDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }
                    removeDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }
                    move: Transition { StyledNumberAnimation { properties: "x,y" } }
                    moveDisplaced: Transition { StyledNumberAnimation { properties: "x,y" } }

                    //-------------------------------------------------------------------
                    // Server Filter model
                    //-------------------------------------------------------------------
                    ServerListProxyModel
                    {
                        id: serverFilterModel
                        sourceModel: ServerManager.serverListModel
                        filterText: searchBarTF.text
                        hideUnfavorited: false
                    }

                    //-------------------------------------------------------------------
                    // Focus Grabber
                    //-------------------------------------------------------------------
                    TapHandler
                    {
                        onTapped: serverGridView.forceActiveFocus()
                    }
                }
            }
        }
    }

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property HomePageSettings _homePageSettings: SettingsManager.homePageSettings
}
