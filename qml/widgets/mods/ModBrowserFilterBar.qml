//---------------------------------------------------------------------------
// Filename: ModBrowserFilterBar.qml
// Author: Charles Bassani
// Description: Source, search, project type and result filters of the mod
//              browser
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModBrowserModel browser
    property bool networkOnline: false
    property bool modpacksSupported: false
    property string contentPlural: qsTr("Mods")
    property string contentPluralLower: qsTr("mods")

    //Only toggled here; the results list applies it
    property bool hideInstalled: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _browsingModpacks: root.browser.modpacks

    //CurseForge appears once a key is saved in the app settings
    readonly property bool _curseForgeAvailable: SettingsManager.appSettings.curseForgeApiKey.length > 0

    //Keeps the last known count visible while switching or searching so the row stays stable
    property int _lastTotalHits: 0
    property bool _wasLoading: false
    readonly property int _displayedHits: root.browser.loading && root.browser.totalHits === 0
                                          ? root._lastTotalHits
                                          : root.browser.totalHits
    readonly property string _resultText: root._displayedHits === 1
                                          ? qsTr("1 result")
                                          : qsTr("%1 results").arg(root._displayedHits)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function applySearchText()
    {
        root.browser.searchText = toolbar.text
    }

    function focusSearch()
    {
        toolbar.focusSearch()
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.browser
        function onServerChanged() { root._lastTotalHits = 0 }

        function onLoadingChanged()
        {
            if(root._wasLoading && !root.browser.loading)
                root._lastTotalHits = root.browser.totalHits
            root._wasLoading = root.browser.loading
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    TextMetrics
    {
        id: resultMetrics
        font: ThemeManager.captionFont
        text: qsTr("99999 results")
    }

    Timer
    {
        id: searchDebounce
        interval: 450
        onTriggered:
        {
            if(!root.networkOnline) return
            root.applySearchText()
            root.browser.search()
        }
    }

    Rectangle /* Source Switch */
    {
        objectName: "modsSourceSwitch"
        visible: root._curseForgeAvailable
        enabled: root.networkOnline
        opacity: enabled ? 1.0 : 0.4
        implicitWidth: sourceRow.implicitWidth + 8
        implicitHeight: ThemeManager.fieldHeightPx
        radius: ThemeManager.innerRadiusPx
        color: "transparent"
        border.width: ThemeManager.borderWidthPx
        border.color: ThemeManager.surface3

        Row
        {
            id: sourceRow
            anchors.centerIn: parent
            spacing: 2

            ModSegmentButton
            {
                objectName: "modsSourceModrinth"
                text: "Modrinth"
                selected: root.browser.source !== "curseforge"
                onClicked: root.browser.source = "modrinth"
            }

            ModSegmentButton
            {
                objectName: "modsSourceCurseForge"
                text: "CurseForge"
                selected: root.browser.source === "curseforge"
                onClicked: root.browser.source = "curseforge"
            }
        }
    }

    PageToolbar
    {
        id: toolbar
        searchName: "modsBrowserSearch"
        searchEnabled: root.networkOnline
        resultText: root._resultText
        resultMinWidth: resultMetrics.width
        onTextChanged: searchDebounce.restart()

        Row /* Grouped so mod-only filters collapse smoothly without a gap */
        {
            spacing: 0

            StyledRowLayout /* Project Type Switch */
            {
                visible: root.modpacksSupported
                height: ThemeManager.fieldHeightPx

                IconButton /* Mods Type */
                {
                    objectName: "modsTypeModsButton"
                    implicitWidth: ThemeManager.fieldHeightPx
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    active: !root._browsingModpacks
                    iconSource: "../../rsc/icons/puzzle.svg"
                    toolTipText: root.contentPlural
                    onClicked: root.browser.modpacks = false
                }

                IconButton /* Modpacks Type */
                {
                    objectName: "modsTypeModpacksButton"
                    implicitWidth: ThemeManager.fieldHeightPx
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    active: root._browsingModpacks
                    iconSource: "../../rsc/icons/layers.svg"
                    toolTipText: qsTr("Modpacks")
                    onClicked: root.browser.modpacks = true
                }
            }

            Item /* Mod-Only Filters */
            {
                id: modOnlySlot
                readonly property real _leftGap: root.modpacksSupported ? ThemeManager.contentSpacingPx : 0
                readonly property real _targetWidth: root._browsingModpacks ? 0
                                                     : modOnlySlot._leftGap + modOnlyRow.implicitWidth
                property bool _ready: false

                width: _targetWidth
                implicitWidth: width
                height: ThemeManager.fieldHeightPx
                clip: true
                Component.onCompleted: Qt.callLater(function() { modOnlySlot._ready = true })

                Behavior on width
                {
                    enabled: modOnlySlot._ready
                    StyledNumberAnimation {}
                }

                StyledRowLayout
                {
                    id: modOnlyRow
                    anchors.left: parent.left
                    anchors.leftMargin: modOnlySlot._leftGap
                    anchors.verticalCenter: parent.verticalCenter

                    ModServerSideChip
                    {
                        visible: !root._browsingModpacks
                        browser: root.browser
                        networkOnline: root.networkOnline
                        contentPluralLower: root.contentPluralLower
                        onToggled:
                        {
                            searchDebounce.stop()
                            root.applySearchText()
                            root.browser.serverSideOnly = !root.browser.serverSideOnly
                        }
                    }

                    IconButton /* Hide Installed Chip */
                    {
                        objectName: "modsHideInstalledChip"
                        visible: !root._browsingModpacks
                        implicitWidth: ThemeManager.fieldHeightPx
                        implicitHeight: ThemeManager.fieldHeightPx
                        enabled: root.networkOnline
                        active: root.hideInstalled
                        iconSource: "../../rsc/icons/eyeOff.svg"
                        toolTipText: root.hideInstalled ? qsTr("Show installed") : qsTr("Hide installed")
                        onClicked: root.hideInstalled = !root.hideInstalled
                    }
                }
            }

            Item /* Category Filter */
            {
                width: ThemeManager.contentSpacingPx + categoryFilter.width
                implicitWidth: width
                height: ThemeManager.fieldHeightPx

                CategoryFilterButton
                {
                    id: categoryFilter
                    objectName: "modsCategoryFilterButton"
                    namePrefix: "mods"
                    anchors.right: parent.right
                    width: implicitWidth
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    categories: root.browser.categories
                    selected: root.browser.selectedCategories
                    loading: root.browser.categoriesLoading
                    onOpening: root.browser.fetchCategories()
                    onCategoryToggled: (name) => root.browser.toggleCategory(name)
                    onClearRequested: root.browser.clearCategories()
                }
            }
        }
    }
}
