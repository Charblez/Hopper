//---------------------------------------------------------------------------
// Filename: ModBrowserView.qml
// Author: Charles Bassani
// Description: Modrinth or CurseForge search with filters and endless results
//---------------------------------------------------------------------------
pragma ComponentBehavior: Bound

import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ModBrowserModel browser
    required property ModInstaller installer

    //Source and type switches only search while the view is showing
    property bool active: false
    property bool networkOnline: false
    property bool modpacksSupported: false
    property string contentPlural: qsTr("Mods")
    property string contentPluralLower: qsTr("mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _browsingModpacks: root.browser.modpacks
    readonly property string _browseNounLower: _browsingModpacks ? qsTr("modpacks") : contentPluralLower

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal backRequested()
    signal detailsRequested(var project)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Starts again from the first page
    function search()
    {
        filterBar.applySearchText()
        root.browser.search()
        root.browser.fetchCategories()
    }

    function focusSearch()
    {
        filterBar.focusSearch()
    }

    function _refresh()
    {
        if(root.active && root.networkOnline) root.search()
    }

    function _visibleCount()
    {
        let count = 0
        for(let i = 0; i < resultList.count; ++i)
        {
            const project = root.browser.projectAt(i)
            const projectId = project && project.projectId ? project.projectId : ""
            if(!filterBar.hideInstalled || !root.installer.isInstalled(projectId)) count += 1
        }
        return count
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.browser
        function onSourceChanged() { root._refresh() }
        function onModpacksChanged() { root._refresh() }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout /* Back, Breadcrumb & Result Count */
    {
        Layout.fillWidth: true
        spacing: 6

        IconButton /* Back */
        {
            objectName: "modsBrowserBackButton"
            iconSize: 18
            iconRotation: 180
            iconSource: "../../rsc/icons/chevron.svg"
            toolTipText: qsTr("Back")
            onClicked: root.backRequested()
        }

        ModCrumb
        {
            text: root.contentPlural
            onActivated: root.backRequested()
        }

        ModCrumbSeparator {}

        ModCrumb
        {
            current: true
            text: root._browsingModpacks ? qsTr("Modpacks") : qsTr("Browse")
        }

        HorizontalSpacer {}

        StyledText /* Result Count */
        {
            text: root.browser.totalHits > 0 ? qsTr("%1 results").arg(root.browser.totalHits) : ""
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
        }
    }

    ModBrowserFilterBar
    {
        id: filterBar
        Layout.fillWidth: true
        browser: root.browser
        networkOnline: root.networkOnline
        modpacksSupported: root.modpacksSupported
        contentPlural: root.contentPlural
        contentPluralLower: root.contentPluralLower
    }

    ModCategoryChips
    {
        Layout.fillWidth: true
        browser: root.browser
    }

    Separator {}

    Item
    {
        Layout.fillWidth: true
        Layout.fillHeight: true

        ModListView
        {
            id: resultList
            objectName: "modsBrowserList"
            anchors.fill: parent
            cacheBuffer: 240
            reuseItems: true
            model: root.browser

            //Loads the next page near the end of the list
            onContentYChanged:
            {
                if(root.networkOnline && root.browser.hasMore && !root.browser.loading
                   && contentY + height > contentHeight - 240)
                    root.browser.loadMore()
            }

            delegate: Item
            {
                id: resultCell
                required property int index
                required property string projectId
                required property string title
                required property string description
                required property string author
                required property string iconUrl
                required property string categories
                required property var downloads
                required property bool downloadable
                readonly property bool installed: !root._browsingModpacks && root.installer.isInstalled(resultCell.projectId)
                readonly property bool hiddenByFilter: filterBar.hideInstalled && installed

                width: resultList.rowWidth
                visible: !hiddenByFilter
                implicitHeight: hiddenByFilter ? 0 : resultCard.implicitHeight
                height: implicitHeight

                ModBrowserCard
                {
                    id: resultCard
                    anchors.fill: parent
                    title: resultCell.title
                    description: resultCell.description
                    author: resultCell.author
                    iconUrl: resultCell.iconUrl
                    categories: resultCell.categories
                    downloads: Number(resultCell.downloads)
                    installed: resultCell.installed
                    downloadable: resultCell.downloadable
                    downloadToolTip: root._browsingModpacks ? qsTr("Install modpack") : qsTr("Download")

                    onDetailsRequested: root.detailsRequested(root.browser.projectAt(resultCell.index))
                    onOpenPageRequested: root.installer.openPage(root.browser.projectAt(resultCell.index))
                    onDownloadRequested:
                    {
                        const project = root.browser.projectAt(resultCell.index)
                        if(root._browsingModpacks) root.installer.installModpack(project)
                        else root.installer.install(project)
                    }
                }
            }
        }

        ModEmptyState /* Empty, Loading & Offline States */
        {
            readonly property bool _allHidden: filterBar.hideInstalled && resultList.count > 0

            anchors.centerIn: parent
            visible: resultList.count === 0
                     || (filterBar.hideInstalled && !root.browser.loading && root._visibleCount() === 0)
            spinning: root.browser.loading
            iconSource: !root.networkOnline ? "../../rsc/icons/plug.svg"
                      : root.browser.loading ? "../../rsc/icons/refresh.svg"
                      : _allHidden ? "../../rsc/icons/eyeOff.svg"
                      : "../../rsc/icons/search.svg"
            message: !root.networkOnline ? qsTr("Offline")
                   : root.browser.loading ? qsTr("Searching…")
                   : _allHidden ? qsTr("All loaded results are installed")
                   : qsTr("No %1 found").arg(root._browseNounLower)
        }
    }
}
