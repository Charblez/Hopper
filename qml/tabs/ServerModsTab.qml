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
Item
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

    function _unloadDetailsNow()
    {
        detailsUnloadTimer.stop()
        if(detailsLoader.item) detailsLoader.item.clear()
        detailsLoader.active = false
    }

    function _closeBrowser()
    {
        root.activeView = root.installedViewIndex
        root._unloadDetailsNow()
        root._browser.clear()
    }

    function _openDetails(project, installed)
    {
        if(!project) return

        detailsUnloadTimer.stop()
        detailsLoader.active = true
        if(detailsLoader.item)
            detailsLoader.item.show(project, installed, !installed && root._browser.modpacks)
        //A second click while the view slides in must not return to itself
        if(root.activeView !== root.detailsViewIndex) root.detailsReturnView = root.activeView
        root.activeView = root.detailsViewIndex
    }

    function _closeDetails()
    {
        root.activeView = root.detailsReturnView
        if(detailsLoader.item) detailsLoader.item.clear()
        detailsUnloadTimer.restart()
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
        if(detailsLoader.item) detailsLoader.item.clear()
        detailsUnloadTimer.restart()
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
        root._unloadDetailsNow()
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
    EmptyState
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
            width: viewport.width
            height: viewport.height
            x: (root.activeView === root.installedViewIndex ? 0 : -viewport.width)

            manager: modManager
            networkOnline: root.networkOnline
            contentPluralLower: root.contentPluralLower
            onBrowseRequested: root._openBrowser()
            onConflictReviewRequested: conflictPopup.start()
            onDetailsRequested: (project) => root._openDetails(project, true)

            Behavior on x { StyledNumberAnimation {} }
        }

        // Kept mounted on tab visit because ModsTests inspects it before Browse is clicked.
        ModBrowserView
        {
            id: browserView
            objectName: "modsBrowserView"
            width: viewport.width
            height: viewport.height
            x: (root.activeView === root.browserViewIndex ? 0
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

        Timer
        {
            id: detailsUnloadTimer
            interval: ThemeManager.transitionTime + 20
            onTriggered: if(root.activeView !== root.detailsViewIndex) root._unloadDetailsNow()
        }

        Loader
        {
            id: detailsLoader
            width: viewport.width
            height: viewport.height
            x: (root.activeView === root.detailsViewIndex ? 0 : viewport.width)
            active: false
            sourceComponent: detailsViewComponent

            Behavior on x { StyledNumberAnimation {} }
        }

        Component
        {
            id: detailsViewComponent

            ModDetailsView
            {
                objectName: "modsDetailsView"
                browser: root._browser
                installer: modInstaller
                networkOnline: root.networkOnline
                openedFromBrowser: root.detailsReturnView === root.browserViewIndex
                contentSingular: root.contentSingular
                contentPlural: root.contentPlural
                onBackRequested: root._closeDetails()
                onHomeRequested: root._goHome()
            }
        }
    }

    //-----------------------------------------------------------------------
    // Download Progress
    //-----------------------------------------------------------------------
    ModDownloadProgress
    {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: ThemeManager.contentSpacingPx
        z: 10
        manager: modManager
        contentPlural: root.contentPlural
        contentPluralLower: root.contentPluralLower
    }
}
