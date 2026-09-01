//---------------------------------------------------------------------------
// Filename: SideBar.qml
// Author: Charles Bassani
// Description: Side bar for app navigation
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
Rectangle
{
    //-----------------------------------------------------------------------
    // Signal Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ServerManager.serverListModel

        function onModelReset()
        {
            root._recentServer = null
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    color: ThemeManager.surface1
    Layout.fillHeight: true
    implicitWidth: root.collapsed ? 75 : 200



    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        anchors.margins: ThemeManager.contentSpacingPx
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.right: bar.left

        Layout.fillWidth: true

        ButtonGroup { id: sideBarButtonGroup }

        //-------------------------------------------------------------------
        // Page Buttons
        //-------------------------------------------------------------------
        PageSelectorRadioButton
        {
            ButtonGroup.group: sideBarButtonGroup
            text: "Home"
            iconSource: "../../rsc/icons/home.svg"
            collapsed: root.collapsed
            checked: true
            onCheckedChanged: openPage("../pages/HomePage.qml")
        }

        PageSelectorRadioButton
        {
            ButtonGroup.group: sideBarButtonGroup
            text: "Settings"
            iconSource: "../../rsc/icons/settings.svg"
            collapsed: root.collapsed
            onClicked: openPage("../pages/SettingsPage.qml")
        }


        //-------------------------------------------------------------------
        // Recent Server Section
        //-------------------------------------------------------------------
        SectionHeader
        {
            visible: root._recentServer !== null
            leftBarOn: false
            text: root.collapsed ? "" : "Recent"
            textColor: ThemeManager.contrastDull
            barColor: ThemeManager.surface2
            font.pixelSize: 10
        }

        //-------------------------------------------------------------------
        // Recent Server Item
        //-------------------------------------------------------------------
        Item
        {
            id: recentServerContainer

            Layout.fillWidth: true
            Layout.preferredHeight: root._recentServer ? recentServerLoader.implicitHeight : 0
            clip: true
            visible: opacity > 0
            opacity: root._recentServer ? 1.0 : 0.0

            Behavior on opacity { StyledNumberAnimation {} }
            Behavior on Layout.preferredHeight { StyledNumberAnimation {} }

            Loader
            {
                id: recentServerLoader
                anchors.fill: parent

                active: root._recentServer !== null

                sourceComponent: SideBarServerButton
                {
                    ButtonGroup.group: sideBarButtonGroup
                    collapsed: root.collapsed
                    server: root._recentServer
                    onClicked: if(checked && server) openServerDashboard(server)

                    Connections
                    {
                        target: server

                        function onFavoritedChanged()
                        {
                            if(server.favorited) root._recentServer = null
                        }
                    }
                }
            }

            Behavior on y { StyledNumberAnimation {} }
        }

        //-------------------------------------------------------------------
        // Favorited Servers
        //-------------------------------------------------------------------
        SectionHeader
        {
            leftBarOn: false
            text: root.collapsed ? "" : "Favorites"
            textColor: ThemeManager.contrastDull
            font.pixelSize: 10

            Behavior on y { StyledNumberAnimation {} }
        }

        ServerListProxyModel
        {
            id: serverFilterModel
            sourceModel: ServerManager.serverListModel
            hideUnfavorited: true
        }
        ListView
        {
            id: favoritedListView
            model: serverFilterModel
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: ThemeManager.contentSpacingPx

            delegate: SideBarServerButton
            {
                ButtonGroup.group: sideBarButtonGroup

                required property Server modelData

                width: favoritedListView.width
                collapsed: root.collapsed
                server: modelData ? modelData : null
                opacity: 0.0

                SequentialAnimation on opacity
                {
                    running: true
                    PauseAnimation { duration: ThemeManager.transitionTime }
                    StyledNumberAnimation { to: 1.0 }
                }

                onClicked:
                {
                    if(checked) openServerDashboard(modelData)
                }
            }

            Behavior on y { StyledNumberAnimation {} }

            remove: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
            addDisplaced: Transition { StyledNumberAnimation { property: "y" } }
            removeDisplaced: Transition { StyledNumberAnimation { property: "y" } }
            move: Transition { StyledNumberAnimation { property: "y" } }
            moveDisplaced: Transition { StyledNumberAnimation { property: "y" } }
        }

        StyledButton
        {
            id: collapseButton
            checked: true
            Layout.fillWidth: true
            implicitHeight: ThemeManager.fieldHeightPx
            iconSource: "../../rsc/icons/chevron.svg"
            radius: ThemeManager.innerRadiusPx / 2

            backgroundColor: ThemeManager.surface1
            backgroundColorHovered: ThemeManager.surface2

            borderColor: ThemeManager.surface1
            borderColorHovered: ThemeManager.surface3

            contentColor: ThemeManager.contrastDull
            contentColorHovered: ThemeManager.contrast

            iconRotation: root.collapsed ? 0 : 180
            iconSize: 16

            onClicked: root.collapsed = !root.collapsed
        }
    }

    Rectangle
    {
        id: bar

        anchors.top: parent.top
        anchors.right: parent.right
        anchors.bottom: parent.bottom

        width: 2
        color: ThemeManager.surface2
        Layout.fillHeight: true
    }

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on implicitWidth { StyledNumberAnimation {} }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function openServerDashboard(serverData)
    {
        if(!serverData.favorited)
        {
            _recentServer = serverData
            recentServerLoader.item.checked = true
        }
        else
        {
            _recentServer = null
            for(let i = 0; i < favoritedListView.count; ++i)
            {
                let item = favoritedListView.itemAtIndex(i)
                if(item.server.id === serverData.id)
                {
                    item.checked = true
                    break
                }
            }
        }
        stackView.replace("../pages/ServerDashboardPage.qml", { server: serverData}, StackView.Immediate)
    }

    function openPage(page)
    {
        stackView.replace(page, StackView.Immediate)
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property StackView stackView
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property HomePageSettings _homePageSettings: SettingsManager.homePageSettings
    property Server _recentServer: null
}
