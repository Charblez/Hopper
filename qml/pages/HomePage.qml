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
    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: 12
        spacing: ThemeManager.contentSpacingPx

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
                Layout.preferredWidth: 120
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
                    readonly property int cardWidth:
                    {
                        switch(AppConfigManager.homePageCardSize)
                        {
                            case ServerCard.CardSizes.SMALL: return 175
                            case ServerCard.CardSizes.MEDIUM: return 250
                            case ServerCard.CardSizes.LARGE: return 325
                            default: return 250
                        }
                    }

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
                        size: AppConfigManager.homePageCardSize
                        opacity: 0.0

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
                            }
                        }
                    }

                    Behavior on Layout.preferredWidth { StyledNumberAnimation {} }

                    //-------------------------------------------------------------------
                    // Card Transitions
                    //-------------------------------------------------------------------
                    remove: Transition { StyledNumberAnimation { property: "opacity"; to: 0.0 } }
                    displaced: Transition { StyledNumberAnimation { properties: "x,y" } }

                    //-------------------------------------------------------------------
                    // Server Filter model
                    //-------------------------------------------------------------------
                    ServerListFilterProxyModel
                    {
                        id: serverFilterModel
                        sourceModel: ServerManager.serverListModel
                        filterText: searchBarTF.text
                        sortMode: AppConfigManager.homePageSortMode
                        sortDirection: AppConfigManager.homePageSortDir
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
}
