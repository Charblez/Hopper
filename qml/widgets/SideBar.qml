//---------------------------------------------------------------------------
// Filename: SideBar.qml
// Author: Charles Bassani
// Description: Side bar for app navigation
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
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
            root._lastServer = null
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
        spacing: 0
        anchors.margins: ThemeManager.contentSpacingPx
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        anchors.right: bar.left

        Layout.fillWidth: true

        ButtonGroup { id: sideBarButtonGroup }

        //-------------------------------------------------------------------
        // App Brand Header
        //-------------------------------------------------------------------
        Item
        {
            id: brandHeader
            Layout.fillWidth: true
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            implicitHeight: 36

            Image
            {
                id: brandLogo
                width: 30
                height: 30
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: root.collapsed ? (parent.width - width) / 2
                                                   : ThemeManager.contentSpacingPx
                source: "../../rsc/icons/hopper.svg"
                sourceSize.width: 60
                sourceSize.height: 60
                fillMode: Image.PreserveAspectFit
                smooth: true
                mipmap: true

                Behavior on anchors.leftMargin { StyledNumberAnimation {} }
            }

            StyledText
            {
                id: brandTitle
                text: qsTr("Hopper")
                font: ThemeManager.subheadingFont
                color: ThemeManager.contrast
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: brandLogo.right
                anchors.leftMargin: ThemeManager.contentSpacingPx
                anchors.right: parent.right
                elide: Text.ElideRight
                opacity: root.collapsed ? 0.0 : 1.0

                Behavior on opacity { StyledNumberAnimation {} }
            }
        }

        Separator
        {
            Layout.fillWidth: true
            Layout.bottomMargin: ThemeManager.contentSpacingPx
        }

        //-------------------------------------------------------------------
        // Page Buttons
        //-------------------------------------------------------------------
        PageSelectorRadioButton
        {
            id: homeButton
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            ButtonGroup.group: sideBarButtonGroup
            text: "Home"
            iconSource: "../../rsc/icons/home.svg"
            collapsed: root.collapsed
            checked: root._refresh >= 0 && root.stackView.currentItem instanceof HomePage
            onClicked: root.openPage("../pages/HomePage.qml")
        }

        PageSelectorRadioButton
        {
            id: settingsButton
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            ButtonGroup.group: sideBarButtonGroup
            text: "Settings"
            iconSource: "../../rsc/icons/settings.svg"
            collapsed: root.collapsed
            checked: root._refresh >= 0 && root.stackView.currentItem instanceof SettingsPage
            onClicked: root.openPage("../pages/SettingsPage.qml")
        }


        //-------------------------------------------------------------------
        // Recent Server Section
        //-------------------------------------------------------------------
        Item
        {
            id: recentSection

            Layout.fillWidth: true
            Layout.minimumHeight: 0
            Layout.preferredHeight: reveal * (recentContent.implicitHeight + ThemeManager.contentSpacingPx)
            Layout.maximumHeight: Layout.preferredHeight
            clip: true
            visible: reveal > 0
            opacity: reveal

            // Keep the button alive while closing and animate the space
            // reserved by the layout so Favorites moves with the section.
            property real reveal: root._recentServer !== null ? 1 : 0
            property Server currentServer: root._recentServer
            property Server displayedServer: null
            onCurrentServerChanged: if(currentServer) displayedServer = currentServer
            Behavior on reveal { StyledNumberAnimation {} }

            StyledColumnLayout
            {
                id: recentContent
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right

                SectionHeader
                {
                    leftBarOn: false
                    text: root.collapsed ? "" : "Recent"
                    textColor: ThemeManager.contrastDull
                    barColor: ThemeManager.surface2
                    font: ThemeManager.captionFont
                }

                Loader
                {
                    id: recentServerLoader
                    Layout.fillWidth: true
                    Layout.preferredHeight: ThemeManager.fieldHeightPx * 1.5
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight
                    active: recentSection.visible

                    sourceComponent: SideBarServerButton
                    {
                        ButtonGroup.group: sideBarButtonGroup
                        collapsed: root.collapsed
                        server: recentSection.displayedServer
                        checked: root._refresh >= 0 && root._recentServer !== null && server === root._activeServer
                        enabled: root._recentServer !== null
                        onClicked: root.openServerDashboardFromIcon(server, iconItem)
                    }
                }
            }
        }

        //-------------------------------------------------------------------
        // Favorited Servers
        //-------------------------------------------------------------------
        SectionHeader
        {
            id: favoritesHeader
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            visible: favoritedListView.count > 0
            leftBarOn: false
            text: root.collapsed ? "" : "Favorites"
            textColor: ThemeManager.contrastDull
            font: ThemeManager.captionFont
        }

        ServerListProxyModel
        {
            id: serverFilterModel
            sourceModel: ServerManager.serverListModel
            hideUnfavorited: true
        }
        ScrollView
        {
            id: favoritesScrollView
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.minimumHeight: 0
            Layout.preferredHeight: 0
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            ListView
            {
                id: favoritedListView
                model: serverFilterModel
                clip: true
                spacing: ThemeManager.contentSpacingPx
                boundsBehavior: Flickable.StopAtBounds

                delegate: SideBarServerButton
                {
                    ButtonGroup.group: sideBarButtonGroup

                    required property Server modelData

                    width: favoritedListView.width
                    collapsed: root.collapsed
                    server: modelData
                    checked: root._refresh >= 0 && server !== null && server === root._activeServer
                    onClicked: root.openServerDashboardFromIcon(server, iconItem)
                }

                add: Transition { StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 } }
                remove: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
                addDisplaced: Transition { StyledNumberAnimation { property: "y" } }
                removeDisplaced: Transition { StyledNumberAnimation { property: "y" } }
                move: Transition { StyledNumberAnimation { property: "y" } }
                moveDisplaced: Transition { StyledNumberAnimation { property: "y" } }
            }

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
        _openServer(serverData, null)
    }

    function openServerDashboardFromIcon(serverData, sourceIcon)
    {
        _openServer(serverData, sourceIcon)
    }

    function _openServer(serverData, sourceIcon)
    {
        //Opening the same server again would throw away its page
        if(!serverData || serverData === _activeServer) return

        _leave(() =>
        {
            _lastServer = serverData
            const animate = sourceIcon !== undefined && sourceIcon !== null && iconTransition !== null
            if(animate && iconTransition.capture(serverData, sourceIcon))
            {
                const page = stackView.replace("../pages/ServerDashboardPage.qml",
                                               { server: serverData, headerIconHidden: true })
                iconTransition.launch(page)
            }
            else
            {
                if(iconTransition !== null) iconTransition.cancel()
                stackView.replace("../pages/ServerDashboardPage.qml",
                                  { server: serverData },
                                  StackView.Immediate)
            }
        })
    }

    function openPage(page)
    {
        _leave(() =>
        {
            if(iconTransition !== null) iconTransition.cancel()
            stackView.replace(page, StackView.Immediate)
        })
    }

    //For when there is nothing left to save, such as after deleting the server
    function leaveServer()
    {
        if(iconTransition !== null) iconTransition.cancel()
        stackView.replace("../pages/HomePage.qml", StackView.Immediate)
    }

    //Asks about unsaved edits first
    function _leave(proceed)
    {
        const page = stackView.currentItem
        //The clicked button checked itself; put the highlight back on this page
        if(!unsavedChanges.guard(page ? page.edits : null, proceed)) _refresh += 1
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property StackView stackView
    required property UnsavedChangesPopup unsavedChanges
    property Item iconTransition: null
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property Server _lastServer: null
    property int _refresh: 0    //Re-evaluates which button is checked
    readonly property Server _recentServer: _lastServer && !_lastServer.favorited ? _lastServer : null
    readonly property Server _activeServer: stackView.currentItem instanceof ServerDashboardPage
                                           ? stackView.currentItem.server : null
}
