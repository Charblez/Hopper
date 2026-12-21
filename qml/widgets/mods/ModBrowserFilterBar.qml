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
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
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

    PageToolbar
    {
        id: toolbar
        searchName: "modsBrowserSearch"
        searchEnabled: root.networkOnline
        resultText: root.browser.totalHits > 0 ? qsTr("%1 results").arg(root.browser.totalHits) : ""
        onTextChanged: searchDebounce.restart()

        leading: Rectangle /* Source Switch */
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

        IconButton /* Mods Type */
        {
            objectName: "modsTypeModsButton"
            visible: root.modpacksSupported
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
            visible: root.modpacksSupported
            implicitWidth: ThemeManager.fieldHeightPx
            implicitHeight: ThemeManager.fieldHeightPx
            enabled: root.networkOnline
            active: root._browsingModpacks
            iconSource: "../../rsc/icons/layers.svg"
            toolTipText: qsTr("Modpacks")
            onClicked: root.browser.modpacks = true
        }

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

        CategoryFilterButton
        {
            objectName: "modsCategoryFilterButton"
            namePrefix: "mods"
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
