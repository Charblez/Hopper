//---------------------------------------------------------------------------
// Filename: ServerModsTab.qml
// Author: Charles Bassani
// Description: Installed mods or plugins plus a browser with category
//              filters and project details, for flavors that load add-ons
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int installedViewIndex: 0
    readonly property int browserViewIndex: 1
    readonly property int detailsViewIndex: 2
    property int activeView: installedViewIndex
    property int detailsReturnView: installedViewIndex

    //Jumps the browser across the screen without sliding when going straight
    //from details back to the installed list
    property bool _skipBrowserSlide: false

    readonly property string _contentDir: root.server.flavorInfo.contentDirName
    readonly property bool pluginFlavor: _contentDir === "plugins"
    readonly property bool modsSupported: _contentDir.length > 0
    readonly property bool networkOnline: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
    readonly property string contentSingular: pluginFlavor ? qsTr("Plugin") : qsTr("Mod")
    readonly property string contentSingularLower: pluginFlavor ? qsTr("plugin") : qsTr("mod")
    readonly property string contentPlural: pluginFlavor ? qsTr("Plugins") : qsTr("Mods")
    readonly property string contentPluralLower: pluginFlavor ? qsTr("plugins") : qsTr("mods")
    readonly property ModBrowserModel _browser: modManager.browserModel
    readonly property bool modpacksSupported: modsSupported && !pluginFlavor
    readonly property bool serverBusy: root.server.status === Server.STARTING
                                       || root.server.status === Server.RUNNING
                                       || root.server.status === Server.STOPPING
                                       || root.server.status === Server.GENERATING

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _openBrowser()
    {
        if(!root.networkOnline)
        {
            NotificationManager.show(qsTr("Internet connection required to browse %1.").arg(root.contentPluralLower), "warning")
            return
        }

        modInstaller.forgetRequested()
        root.activeView = root.browserViewIndex
        browserView.search()
        Qt.callLater(function() { browserView.focusSearch() })
    }

    function _closeBrowser()
    {
        root.activeView = root.installedViewIndex
        detailsView.clear()
        root._browser.clear()
    }

    function _openDetails(project, installed)
    {
        if(!project) return

        detailsView.show(project, installed, !installed && root._browser.modpacks)
        //A second click while the view slides in must not return to itself
        if(root.activeView !== root.detailsViewIndex) root.detailsReturnView = root.activeView
        root.activeView = root.detailsViewIndex
    }

    function _closeDetails()
    {
        root.activeView = root.detailsReturnView
        detailsView.clearAfterSlide()
    }

    //Back to the installed list from any view
    function _goHome()
    {
        if(root.activeView === root.browserViewIndex)
        {
            root._closeBrowser()
            return
        }

        const fromBrowser = root.detailsReturnView === root.browserViewIndex
        root._skipBrowserSlide = fromBrowser
        root.activeView = root.installedViewIndex
        root.detailsReturnView = root.installedViewIndex
        detailsView.clearAfterSlide()
        if(fromBrowser) root._browser.clear()
        Qt.callLater(function() { root._skipBrowserSlide = false })
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: modManager
        function onErrorOccurred(message) { NotificationManager.show(message, "bad") }
        function onInstallFinished() { NotificationManager.show(qsTr("%1 downloaded.").arg(root.contentPlural), "good") }

        function onModpackInstalled(title, blockedFiles)
        {
            NotificationManager.show(qsTr("%1 installed.").arg(title), "good")
            if(blockedFiles.length > 0) modpackPopup.showBlocked(title, blockedFiles)
        }
    }

    Connections
    {
        target: NetworkConnectionManager
        function onConnectionStateChanged()
        {
            if(!root.networkOnline && root.activeView === root.browserViewIndex) root._closeBrowser()
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverModsTab"
    clip: true

    onServerChanged:
    {
        detailsView.clear()
        root.activeView = root.installedViewIndex
        root.detailsReturnView = root.installedViewIndex
        if(root._browser) root._browser.modpacks = false
    }

    //-----------------------------------------------------------------------
    // Models & Popups
    //-----------------------------------------------------------------------
    ModManager
    {
        id: modManager
        objectName: "modManager"
        server: root.server
    }

    ModInstaller
    {
        id: modInstaller
        manager: modManager
        networkOnline: root.networkOnline
        pluginFlavor: root.pluginFlavor
        contentPluralLower: root.contentPluralLower
        onModpackConfirmationRequested: (project) => modpackPopup.confirm(project)
    }

    ModConflictPopup
    {
        id: conflictPopup
        manager: modManager
        contentSingularLower: root.contentSingularLower
    }

    ModpackPopup
    {
        id: modpackPopup
        manager: modManager
        serverBusy: root.serverBusy
    }

    //-----------------------------------------------------------------------
    // Unsupported Flavor
    //-----------------------------------------------------------------------
    ModEmptyState
    {
        anchors.centerIn: parent
        visible: !root.modsSupported
        iconSource: "../../rsc/icons/puzzle.svg"
        message: qsTr("Not available for this server")
    }

    //-----------------------------------------------------------------------
    // Sliding Views
    //-----------------------------------------------------------------------
    Item
    {
        id: viewport
        anchors.fill: parent
        visible: root.modsSupported
        clip: true

        ModInstalledView
        {
            objectName: "modsInstalledView"
            width: viewport.width - ThemeManager.contentSpacingPx * 4
            height: viewport.height - ThemeManager.contentSpacingPx * 4
            y: ThemeManager.contentSpacingPx * 2
            x: ThemeManager.contentSpacingPx * 2
               + (root.activeView === root.installedViewIndex ? 0 : -viewport.width)

            manager: modManager
            networkOnline: root.networkOnline
            contentPlural: root.contentPlural
            contentPluralLower: root.contentPluralLower
            onBrowseRequested: root._openBrowser()
            onConflictReviewRequested: conflictPopup.start()
            onDetailsRequested: (project) => root._openDetails(project, true)

            Behavior on x { StyledNumberAnimation {} }
        }

        ModBrowserView
        {
            id: browserView
            objectName: "modsBrowserView"
            width: viewport.width - ThemeManager.contentSpacingPx * 4
            height: viewport.height - ThemeManager.contentSpacingPx * 4
            y: ThemeManager.contentSpacingPx * 2
            x: ThemeManager.contentSpacingPx * 2
               + (root.activeView === root.browserViewIndex ? 0
                  : (root.activeView === root.detailsViewIndex
                     && root.detailsReturnView === root.browserViewIndex ? -viewport.width : viewport.width))

            browser: root._browser
            installer: modInstaller
            active: root.activeView === root.browserViewIndex
            networkOnline: root.networkOnline
            modpacksSupported: root.modpacksSupported
            contentPlural: root.contentPlural
            contentPluralLower: root.contentPluralLower
            onBackRequested: root._closeBrowser()
            onDetailsRequested: (project) => root._openDetails(project, false)

            Behavior on x
            {
                enabled: !root._skipBrowserSlide
                StyledNumberAnimation {}
            }
        }

        ModDetailsView
        {
            id: detailsView
            objectName: "modsDetailsView"
            width: viewport.width - ThemeManager.contentSpacingPx * 4
            height: viewport.height - ThemeManager.contentSpacingPx * 4
            y: ThemeManager.contentSpacingPx * 2
            x: ThemeManager.contentSpacingPx * 2
               + (root.activeView === root.detailsViewIndex ? 0 : viewport.width)

            browser: root._browser
            installer: modInstaller
            networkOnline: root.networkOnline
            openedFromBrowser: root.detailsReturnView === root.browserViewIndex
            contentSingular: root.contentSingular
            contentPlural: root.contentPlural
            onBackRequested: root._closeDetails()
            onHomeRequested: root._goHome()

            Behavior on x { StyledNumberAnimation {} }
        }
    }

    //-----------------------------------------------------------------------
    // Download Progress
    //-----------------------------------------------------------------------
    ModDownloadProgress
    {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: ThemeManager.contentSpacingPx * 2
        z: 10
        manager: modManager
        contentPlural: root.contentPlural
        contentPluralLower: root.contentPluralLower
    }
}
