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
        function onModelReset() { root._lastServer = null }
    }

    Connections
    {
        target: ClientManager.clientListModel
        function onModelReset() { root._lastClient = null }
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
        SideBarBrand
        {
            Layout.fillWidth: true
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            collapsed: root.collapsed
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

        ModeSwitcher
        {
            id: modeSwitcher
            objectName: "modeSwitcher"
            Layout.fillWidth: true
            Layout.bottomMargin: ThemeManager.contentSpacingPx
            collapsed: root.collapsed
            showClients: root._showClients
            onChosen: (showClients) => root.switchMode(showClients)
        }

        //-------------------------------------------------------------------
        // Recent Section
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
            property real reveal: root._recentInstance !== null ? 1 : 0
            property GameInstance currentInstance: root._recentInstance
            property GameInstance displayedInstance: null
            onCurrentInstanceChanged: if(currentInstance) displayedInstance = currentInstance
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
                    id: recentLoader
                    Layout.fillWidth: true
                    Layout.preferredHeight: ThemeManager.fieldHeightPx * 1.5
                    Layout.minimumHeight: Layout.preferredHeight
                    Layout.maximumHeight: Layout.preferredHeight
                    active: recentSection.visible

                    sourceComponent: SideBarInstanceButton
                    {
                        ButtonGroup.group: sideBarButtonGroup
                        collapsed: root.collapsed
                        instance: recentSection.displayedInstance
                        checked: root._refresh >= 0 && root._recentInstance !== null && instance === root._activeInstance
                        enabled: root._recentInstance !== null
                        onClicked: root.openInstance(instance)
                    }
                }
            }
        }

        //-------------------------------------------------------------------
        // Favorites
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

        GameInstanceListProxyModel
        {
            id: favoritesFilterModel
            sourceModel: root._showClients ? ClientManager.clientListModel : ServerManager.serverListModel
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
                objectName: "favoritesList"
                model: favoritesFilterModel
                clip: true
                spacing: ThemeManager.contentSpacingPx
                boundsBehavior: Flickable.StopAtBounds

                delegate: SideBarInstanceButton
                {
                    ButtonGroup.group: sideBarButtonGroup

                    required property GameInstance modelData

                    width: favoritedListView.width
                    collapsed: root.collapsed
                    instance: modelData
                    checked: root._refresh >= 0 && instance !== null && instance === root._activeInstance
                    onClicked: root.openInstance(instance)
                }

                add: Transition { StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 } }
                remove: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
                addDisplaced: Transition { StyledNumberAnimation { property: "y" } }
                removeDisplaced: Transition { StyledNumberAnimation { property: "y" } }
                move: Transition { StyledNumberAnimation { property: "y" } }
                moveDisplaced: Transition { StyledNumberAnimation { property: "y" } }
            }

        }

        //LEAD: AccountButton { visible: root._showClients; collapsed: root.collapsed; Layout.fillWidth: true }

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
    function openInstance(instance)
    {
        //Opening the same one again would throw away its page
        if(!instance || instance === _activeInstance) return

        _leave(() =>
        {
            if(instance.isClient)
            {
                _lastClient = instance
                stackView.replace("../pages/ClientPage.qml", { client: instance }, StackView.Immediate)
            }
            else
            {
                _lastServer = instance
                stackView.replace("../pages/ServerDashboardPage.qml", { server: instance }, StackView.Immediate)
            }
        })
    }

    function switchMode(showClients)
    {
        _leave(() =>
        {
            SettingsManager.saveShowClients(showClients)
            stackView.replace("../pages/HomePage.qml", StackView.Immediate)
        })
    }

    function openPage(page)
    {
        _leave(() => stackView.replace(page, StackView.Immediate))
    }

    //For when there is nothing left to save, such as after deleting the server
    //or client
    function leaveInstance()
    {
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
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property Server _lastServer: null
    property Client _lastClient: null
    property int _refresh: 0    //Re-evaluates which button is checked
    readonly property bool _showClients: SettingsManager.appSettings.showClients
    readonly property GameInstance _lastInstance: _showClients ? _lastClient : _lastServer
    readonly property GameInstance _recentInstance: _lastInstance && !_lastInstance.favorited ? _lastInstance : null
    readonly property GameInstance _activeInstance: stackView.currentItem instanceof ServerDashboardPage
                                                    ? stackView.currentItem.server
                                                    : stackView.currentItem instanceof ClientPage
                                                      ? stackView.currentItem.client : null
}
