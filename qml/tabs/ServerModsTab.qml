//---------------------------------------------------------------------------
// Filename: ServerModsTab.qml
// Author: Charles Bassani
// Description: Installed mods or plugins plus a browser with category
//              filters and project details, for flavors that load add-ons
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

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
    property bool hideInstalledInBrowser: false

    //Jumps the browser across the screen without sliding when going straight
    //from details back to the installed list
    property bool _skipBrowserSlide: false

    //Projects downloaded this session, so buttons reflect intent before the
    //file lands on disk
    property var _requested: ({})
    property var _selectedMod: ({})
    property bool _selectedModInstalled: false
    property bool _selectedModDetailsLoading: false
    property bool _selectedModOffline: false
    property bool _selectedModIsModpack: false

    readonly property string _contentDir: root.server.flavorInfo.contentDirName
    readonly property bool pluginFlavor: _contentDir === "plugins"
    readonly property bool modsSupported: _contentDir.length > 0
    readonly property bool networkOnline: NetworkConnectionManager.connectionState === NetworkConnectionManager.ONLINE
    readonly property string contentSingular: pluginFlavor ? qsTr("Plugin") : qsTr("Mod")
    readonly property string contentSingularLower: pluginFlavor ? qsTr("plugin") : qsTr("mod")
    readonly property string contentPlural: pluginFlavor ? qsTr("Plugins") : qsTr("Mods")
    readonly property string contentPluralLower: pluginFlavor ? qsTr("plugins") : qsTr("mods")
    readonly property string modrinthProjectPath: pluginFlavor ? "plugin" : "mod"
    readonly property InstalledModsModel _installed: modManager.installedModel
    readonly property ModBrowserModel _browser: modManager.browserModel

    //CurseForge appears once a key is saved in the app settings
    readonly property bool curseForgeAvailable: SettingsManager.appSettings.curseForgeApiKey.length > 0
    readonly property bool modpacksSupported: modsSupported && !pluginFlavor
    readonly property bool browsingModpacks: _browser.modpacks
    readonly property bool serverBusy: root.server.status === Server.STARTING
                                       || root.server.status === Server.RUNNING
                                       || root.server.status === Server.STOPPING
                                       || root.server.status === Server.GENERATING
    readonly property string _browseNounLower: browsingModpacks ? qsTr("modpacks") : contentPluralLower
    readonly property string _detailHtmlText: _detailHtml()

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

        root._requested = ({})
        root.activeView = root.browserViewIndex
        root._browser.searchText = browserSearch.text
        root._browser.search()
        root._browser.fetchCategories()
        Qt.callLater(function() { browserSearch.forceActiveFocus() })
    }

    //Source and type switches start again from the first page
    function _refreshBrowser()
    {
        if(root.activeView !== root.browserViewIndex || !root.networkOnline) return

        root._browser.searchText = browserSearch.text
        root._browser.search()
        root._browser.fetchCategories()
    }

    function _sourceLabel(source)
    {
        return source === "curseforge" ? "CurseForge" : "Modrinth"
    }

    //Project page on its source; installed CurseForge files may lack a URL
    function _projectUrl(map)
    {
        const mod = map || {}
        if(mod.websiteUrl && String(mod.websiteUrl).length > 0) return String(mod.websiteUrl)

        const projectId = String(mod.projectId || "").trim()
        if(mod.source === "curseforge")
            return projectId.length > 0 ? "https://www.curseforge.com/projects/" + encodeURIComponent(projectId) : ""

        const key = String(mod.slug || mod.projectId || "").trim()
        return key.length > 0 ? "https://modrinth.com/" + root.modrinthProjectPath + "/" + encodeURIComponent(key) : ""
    }

    function _confirmModpack(map)
    {
        if(!map || !map.projectId) return
        if(!root.networkOnline)
        {
            NotificationManager.show(qsTr("Internet connection required to install modpacks."), "warning")
            return
        }
        if(map.downloadable === false)
        {
            Qt.openUrlExternally(root._projectUrl(map))
            return
        }

        modpackPopup.confirm(map)
    }

    function _closeBrowser()
    {
        root.activeView = root.installedViewIndex
        root._clearModDetails()
        root._browser.clear()
    }

    function _isInstalled(projectId)
    {
        if(!projectId || projectId.length === 0) return false
        if(root._requested[projectId] === true) return true

        //Reading totalCount re-evaluates bindings whenever the folder is rescanned
        return root._installed.totalCount > 0 && root._installed.isProjectInstalled(projectId)
    }

    function _browserVisibleCount()
    {
        let count = 0
        for(let i = 0; i < resultList.count; ++i)
        {
            const project = root._browser.projectAt(i)
            const projectId = project && project.projectId ? project.projectId : ""
            if(!root.hideInstalledInBrowser || !root._isInstalled(projectId)) count += 1
        }
        return count
    }

    function _download(map)
    {
        if(!map || !map.projectId) return
        if(!root.networkOnline)
        {
            NotificationManager.show(qsTr("Internet connection required to download %1.").arg(root.contentPluralLower), "warning")
            return
        }

        if(map.downloadable === false)
        {
            Qt.openUrlExternally(root._projectUrl(map))
            return
        }

        let next = Object.assign({}, root._requested)
        next[map.projectId] = true
        root._requested = next
        modManager.installProject(map.projectId,
                                  map.title || "",
                                  map.slug || "",
                                  map.iconUrl || "",
                                  map.description || "",
                                  map.author || "",
                                  map.source || "modrinth",
                                  map.websiteUrl || "")
    }

    function _openModDetails(map, installed)
    {
        if(!map) return

        detailClearTimer.stop()
        root._selectedMod = map
        root._selectedModInstalled = installed === true
        root._selectedModDetailsLoading = false
        root._selectedModOffline = !root.networkOnline
        root._selectedModIsModpack = installed !== true && root.browsingModpacks
        root.detailsReturnView = root.activeView === root.detailsViewIndex ? root.detailsReturnView
                                                                           : root.activeView
        root.activeView = root.detailsViewIndex

        const key = root._detailKey()
        if(key.length > 0 && root.networkOnline)
        {
            root._selectedModDetailsLoading = true
            root._browser.fetchProjectDetails(key, String(map.source || "modrinth"))
        }
    }

    function _closeModDetails()
    {
        root.activeView = root.detailsReturnView
        root._selectedModDetailsLoading = false
        detailClearTimer.restart()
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
        root._selectedModDetailsLoading = false
        detailClearTimer.restart()
        if(fromBrowser) root._browser.clear()
        Qt.callLater(function() { root._skipBrowserSlide = false })
    }

    function _clearModDetails()
    {
        root._selectedMod = ({})
        root._selectedModInstalled = false
        root._selectedModDetailsLoading = false
        root._selectedModOffline = false
        root._selectedModIsModpack = false
    }

    function _detailTitle()
    {
        const mod = root._selectedMod || {}
        return String(mod.title || mod.displayName || mod.fileName || root.contentSingular)
    }

    function _detailAuthor()
    {
        const mod = root._selectedMod || {}
        return mod.author ? qsTr("by %1").arg(mod.author) : ""
    }

    function _detailMeta()
    {
        const mod = root._selectedMod || {}
        let parts = []
        if(mod.version) parts.push(mod.version)
        if(mod.categories) parts.push(mod.categories)
        if(mod.downloads !== undefined && Number(mod.downloads) > 0)
            parts.push(qsTr("%1 downloads").arg(root._formatDownloads(Number(mod.downloads))))
        return parts.join("  •  ")
    }

    //Full page when loaded, otherwise the short summary; empty when neither
    function _detailDescription()
    {
        const mod = root._selectedMod || {}
        return String(mod.body || mod.description || "").trim()
    }

    //CurseForge pages arrive as HTML, Modrinth ones as Markdown
    function _detailHtml()
    {
        const mod = root._selectedMod || {}
        const html = String(mod.bodyHtml || "").trim()
        if(html.length > 0) return root._sanitizeHtml(html)

        const text = root._detailDescription()
        return text.length > 0 ? root._markdownToHtml(text) : ""
    }

    //Drops scripts and embeds and sizes images like Modrinth pages
    function _sanitizeHtml(value)
    {
        return String(value || "")
            .replace(/<script[\s\S]*?<\/script>/gi, "")
            .replace(/<style[\s\S]*?<\/style>/gi, "")
            .replace(/<iframe[\s\S]*?<\/iframe>/gi, "")
            .replace(/<img\b[^>]*>/gi, function(tag)
            {
                const src = /\bsrc=["']([^"']+)["']/i.exec(tag)
                const alt = /\balt=["']([^"']*)["']/i.exec(tag)
                if(!src) return ""

                const url = src[1].indexOf("//") === 0 ? "https:" + src[1] : src[1]
                return root._imageHtml(url, alt ? alt[1] : "")
            })
    }

    function _conflictText()
    {
        const count = root._installed.conflictCount
        if(count <= 0) return ""
        return count === 1 ? qsTr("1 conflict between installed %1").arg(root.contentPluralLower)
                           : qsTr("%1 conflicts between installed %2").arg(count).arg(root.contentPluralLower)
    }

    //Minimal Markdown to rich text for Modrinth project pages
    function _stripMarkdownImages(value)
    {
        return String(value || "")
            .replace(/!\[[^\]]*\]\([^)]+\)/g, "")
            .replace(/<img\b[^>]*>/gi, "")
    }

    function _escapeHtml(value)
    {
        return String(value || "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
            .replace(/"/g, "&quot;")
    }

    function _imageHtml(source, alt)
    {
        var src = String(source || "").trim()
        if(src.length === 0)
            return ""

        // QTextDocument may retain every decoded frame of an animated GIF. Keep
        // animation available without letting a single README consume tens of MB.
        if(/\.gif(?:[?#].*)?$/i.test(src))
        {
            var label = String(alt || "Animated image").trim()
            if(label.length === 0)
                label = "Animated image"
            return "<p><a href=\"" + root._escapeHtml(src) + "\">View "
                 + root._escapeHtml(label) + "</a></p>"
        }

        return "<br><img src=\"" + root._escapeHtml(src) + "\" width=\"720\" alt=\"" +
               root._escapeHtml(alt || "") + "\"><br>"
    }

    function _normalizeMarkdownLine(value)
    {
        return String(value || "")
            .replace(/<\/?details[^>]*>/gi, "")
            .replace(/<summary[^>]*>/gi, "")
            .replace(/<\/summary>/gi, "")
            .replace(/<br\s*\/?>/gi, " ")
    }

    function _inlineMarkdownToHtml(value)
    {
        var images = []
        var raw = String(value || "")

        raw = raw.replace(/!\[([^\]]*)\]\(([^)\s]+)(?:\s+["'][^"']*["'])?\)/g,
                          function(match, alt, src)
                          {
                              var index = images.length
                              images.push({ source: src, alt: alt })
                              return "\uE000" + index + "\uE001"
                          })
        raw = raw.replace(/<img\b[^>]*src=["']([^"']+)["'][^>]*alt=["']([^"']*)["'][^>]*>/gi,
                          function(match, src, alt)
                          {
                              var index = images.length
                              images.push({ source: src, alt: alt })
                              return "\uE000" + index + "\uE001"
                          })
        raw = raw.replace(/<img\b[^>]*alt=["']([^"']*)["'][^>]*src=["']([^"']+)["'][^>]*>/gi,
                          function(match, alt, src)
                          {
                              var index = images.length
                              images.push({ source: src, alt: alt })
                              return "\uE000" + index + "\uE001"
                          })
        raw = raw.replace(/<img\b[^>]*src=["']([^"']+)["'][^>]*>/gi,
                          function(match, src)
                          {
                              var index = images.length
                              images.push({ source: src, alt: "" })
                              return "\uE000" + index + "\uE001"
                          })

        var text = root._escapeHtml(raw)

        text = text.replace(/\uE000(\d+)\uE001/g,
                            function(match, index)
                            {
                                var image = images[Number(index)]
                                return image ? root._imageHtml(image.source, image.alt) : ""
                            })

        text = text.replace(/\[([^\]]+)\]\(([^)\s]+)(?:\s+[^)]*)?\)/g,
                            function(match, label, url)
                            {
                                return "<a href=\"" + url + "\">" + label + "</a>"
                            })
        text = text.replace(/`([^`]+)`/g, "<span style=\"font-family: monospace;\">$1</span>")
        text = text.replace(/\*\*([^*]+?)\*\*/g, "<b>$1</b>")
        text = text.replace(/\*([^*]+)\*/g, "<i>$1</i>")
        text = text.replace(/\*\*/g, "")
        return text
    }

    function _markdownToHtml(value)
    {
        var lines = String(value || "").replace(/\r\n/g, "\n").replace(/\r/g, "\n").split("\n")
        var html = []
        var listType = ""
        var inCodeBlock = false

        function closeList()
        {
            if(listType.length > 0)
            {
                html.push("</" + listType + ">")
                listType = ""
            }
        }

        function openList(type)
        {
            if(listType !== type)
            {
                closeList()
                html.push("<" + type + " style=\"margin: 0 0 10px 18px;\">")
                listType = type
            }
        }

        function pushParagraph(text)
        {
            var trimmed = String(text || "").trim()
            if(trimmed.length > 0)
                html.push("<p style=\"margin: 0 0 10px 0;\">" + root._inlineMarkdownToHtml(trimmed) + "</p>")
        }

        for(var i = 0; i < lines.length; ++i)
        {
            var line = root._normalizeMarkdownLine(lines[i]).replace(/\t/g, "    ")
            var trimmed = line.trim()

            if(trimmed.indexOf("```") === 0)
            {
                closeList()
                if(inCodeBlock)
                    html.push("</pre>")
                else
                    html.push("<pre style=\"margin: 0 0 10px 0;\">")
                inCodeBlock = !inCodeBlock
                continue
            }

            if(inCodeBlock)
            {
                html.push(root._escapeHtml(line) + "\n")
                continue
            }

            if(trimmed.length === 0)
            {
                closeList()
                continue
            }

            if(/^\|?\s*:?-{3,}:?\s*(\|\s*:?-{3,}:?\s*)+\|?$/.test(trimmed))
            {
                closeList()
                continue
            }

            var heading = /^(#{1,6})\s+(.+)$/.exec(trimmed)
            if(heading)
            {
                closeList()
                var level = Math.min(3, heading[1].length)
                html.push("<h" + level + " style=\"margin: 12px 0 8px 0;\">" +
                          root._inlineMarkdownToHtml(heading[2]) +
                          "</h" + level + ">")
                continue
            }

            var unordered = /^\s*[-+*]\s+(.+)$/.exec(line)
            if(unordered)
            {
                openList("ul")
                html.push("<li>" + root._inlineMarkdownToHtml(unordered[1]) + "</li>")
                continue
            }

            var ordered = /^\s*\d+[\.)]\s+(.+)$/.exec(line)
            if(ordered)
            {
                openList("ol")
                html.push("<li>" + root._inlineMarkdownToHtml(ordered[1]) + "</li>")
                continue
            }

            if(trimmed.indexOf("|") >= 0 && /^\|?[^|]+\|/.test(trimmed))
            {
                closeList()
                var rawCells = trimmed.replace(/^\|/, "")
                                      .replace(/\|$/, "")
                                      .split("|")
                var cellText = []
                var cellHtml = []
                for(var c = 0; c < rawCells.length; ++c)
                {
                    var cell = rawCells[c].trim()
                    var plain = root._stripMarkdownImages(cell).trim()
                    if(plain.length > 0)
                        cellText.push(plain)
                    if(cell.length > 0)
                        cellHtml.push(root._inlineMarkdownToHtml(cell))
                }

                var joined = cellText.join(" ").toLowerCase()
                if(cellHtml.length > 0 && joined !== "icon description")
                    html.push("<p style=\"margin: 0 0 10px 0;\">" + cellHtml.join(" - ") + "</p>")
                continue
            }

            closeList()
            pushParagraph(trimmed)
        }

        closeList()
        if(inCodeBlock)
            html.push("</pre>")
        return html.join("")
    }

    function _detailKey()
    {
        const mod = root._selectedMod || {}
        return String(mod.projectId || mod.slug || "").trim()
    }

    function _detailSourceLabel()
    {
        return root._sourceLabel(String((root._selectedMod || {}).source || "modrinth"))
    }

    function _detailDownloadable()
    {
        return (root._selectedMod || {}).downloadable !== false
    }

    function _detailProjectId()
    {
        const mod = root._selectedMod || {}
        return String(mod.projectId || "").trim()
    }

    function _detailDownloaded()
    {
        if(root._selectedModIsModpack) return false

        const projectId = root._detailProjectId()
        return root._selectedModInstalled || (projectId.length > 0 && root._isInstalled(projectId))
    }

    function _downloadSelectedMod()
    {
        if(!root._selectedMod || root._detailDownloaded()) return
        if(root._selectedModIsModpack) root._confirmModpack(root._selectedMod)
        else root._download(root._selectedMod)
    }

    function _formatDownloads(count)
    {
        if(count >= 1000000) return (count / 1000000).toFixed(1) + "M"
        if(count >= 1000) return (count / 1000).toFixed(1) + "K"
        return Math.floor(Math.max(0, count)).toString()
    }

    //-----------------------------------------------------------------------
    // Reusable Badge, Breadcrumb & Empty State Components
    //-----------------------------------------------------------------------
    component CountBadge: Rectangle
    {
        property int count: 0

        implicitHeight: 18
        implicitWidth: Math.max(implicitHeight, badgeLabel.implicitWidth + 12)
        radius: implicitHeight / 2
        color: ThemeManager.surface2
        border.width: ThemeManager.borderWidthPx
        border.color: ThemeManager.surface3

        StyledText
        {
            id: badgeLabel
            anchors.centerIn: parent
            text: String(parent.count)
            font.pixelSize: 11
            color: ThemeManager.contrastDull
        }
    }

    //One breadcrumb segment; earlier segments navigate back when clicked
    component Crumb: StyledText
    {
        id: crumb

        property bool current: false

        signal activated()

        font.pixelSize: 15
        color: crumb.current || crumbHover.hovered ? ThemeManager.contrast : ThemeManager.contrastDull

        HoverHandler
        {
            id: crumbHover
            enabled: !crumb.current
            cursorShape: Qt.PointingHandCursor
        }

        TapHandler
        {
            enabled: !crumb.current
            onTapped: crumb.activated()
        }
    }

    component CrumbSeparator: StyledText
    {
        text: "›"
        font.pixelSize: 15
        color: ThemeManager.contrastDull
    }

    //One option of a compact text switch
    component SegmentButton: Button
    {
        id: segment

        property bool selected: false

        implicitHeight: ThemeManager.fieldHeightPx - 8
        leftPadding: 10
        rightPadding: 10
        topPadding: 0
        bottomPadding: 0
        hoverEnabled: true
        focusPolicy: Qt.NoFocus

        background: Rectangle
        {
            radius: Math.max(2, ThemeManager.innerRadiusPx - 2)
            color: segment.selected ? ThemeManager.primaryFill
                 : segment.hovered ? ThemeManager.surface2
                 : "transparent"

            Behavior on color { StyledColorAnimation {} }
        }

        contentItem: StyledText
        {
            text: segment.text
            font.pixelSize: 12
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
            color: segment.selected ? ThemeManager.primary1
                 : segment.hovered ? ThemeManager.contrast
                 : ThemeManager.contrastDull
        }
    }

    //One 28px icon and one line, like the console's empty states
    component EmptyState: ColumnLayout
    {
        id: emptyState

        property string iconSource: ""
        property string message: ""
        property bool spinning: false

        width: Math.min(parent ? parent.width - 48 : 420, 420)
        spacing: ThemeManager.contentSpacingPx

        Item /* Icon */
        {
            Layout.alignment: Qt.AlignHCenter
            implicitWidth: 28
            implicitHeight: 28

            SvgIcon
            {
                anchors.centerIn: parent
                size: 28
                source: emptyState.iconSource
                color: ThemeManager.contrastDull
            }

            RotationAnimation on rotation
            {
                running: emptyState.spinning && emptyState.visible
                alwaysRunToEnd: true
                from: 0
                to: 360
                duration: 1100
                loops: Animation.Infinite
            }
        }

        StyledText /* Message */
        {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            text: emptyState.message
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: ThemeManager.contrast
        }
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

    Connections
    {
        target: root._browser

        function onProjectDetailsReady(projectIdOrSlug, details)
        {
            const key = root._detailKey()
            if(key.length === 0 || projectIdOrSlug !== key) return

            root._selectedModDetailsLoading = false
            root._selectedMod = Object.assign({}, root._selectedMod, details)
        }

        function onErrorOccurred() { root._selectedModDetailsLoading = false }
        function onSourceChanged() { root._refreshBrowser() }
        function onModpacksChanged() { root._refreshBrowser() }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverModsTab"
    clip: true

    onServerChanged:
    {
        detailClearTimer.stop()
        root._clearModDetails()
        root.activeView = root.installedViewIndex
        root.detailsReturnView = root.installedViewIndex
        if(root._browser) root._browser.modpacks = false
    }

    //-----------------------------------------------------------------------
    // Models & Timers
    //-----------------------------------------------------------------------
    ModManager
    {
        id: modManager
        objectName: "modManager"
        server: root.server
    }

    Timer
    {
        id: detailClearTimer
        interval: 220
        onTriggered: root._clearModDetails()
    }

    Timer
    {
        id: browserSearchDebounce
        interval: 450
        onTriggered:
        {
            if(!root.networkOnline) return
            root._browser.searchText = browserSearch.text
            root._browser.search()
        }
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

        //-------------------------------------------------------------------
        // Installed View
        //-------------------------------------------------------------------
        StyledColumnLayout
        {
            id: installedView
            objectName: "modsInstalledView"
            width: viewport.width - ThemeManager.contentSpacingPx * 4
            height: viewport.height - ThemeManager.contentSpacingPx * 4
            y: ThemeManager.contentSpacingPx * 2
            x: ThemeManager.contentSpacingPx * 2
               + (root.activeView === root.installedViewIndex ? 0 : -viewport.width)

            Behavior on x { StyledNumberAnimation {} }

            StyledRowLayout /* Title, Count & Actions */
            {
                Layout.fillWidth: true
                spacing: 8

                StyledText
                {
                    text: root.contentPlural
                    font.pixelSize: 17
                }

                CountBadge
                {
                    objectName: "modsInstalledCount"
                    Layout.alignment: Qt.AlignVCenter
                    count: root._installed.totalCount
                }

                HorizontalSpacer {}

                IconButton /* Check Updates */
                {
                    objectName: "modsCheckUpdatesButton"
                    enabled: root.networkOnline
                    spinning: modManager.checkingUpdates
                    iconSource: "../../rsc/icons/refresh.svg"
                    toolTipText: modManager.checkingUpdates ? qsTr("Checking for updates…")
                                                            : qsTr("Check for updates")
                    onClicked: if(!modManager.checkingUpdates) modManager.checkForUpdates()
                }

                IconButton /* Browse */
                {
                    objectName: "modsAddButton"
                    iconSize: 18
                    iconSource: "../../rsc/icons/plus.svg"
                    iconColor: root.networkOnline ? ThemeManager.contrastDull : ThemeManager.surface3
                    toolTipText: root.networkOnline ? qsTr("Browse %1").arg(root.contentPluralLower)
                                                    : qsTr("Internet connection required")
                    onClicked: root._openBrowser()
                }
            }

            FeedbackBanner /* Conflicts */
            {
                objectName: "modsConflictBanner"
                kind: "warning"
                text: root._conflictText()

                StyledButton
                {
                    objectName: "modsReviewConflictsButton"
                    implicitWidth: 80
                    implicitHeight: 28
                    secondary: true
                    backgroundColor: "transparent"
                    backgroundColorHovered: ThemeManager.warningFill
                    borderColor: ThemeManager.warning
                    borderColorHovered: ThemeManager.warning
                    contentColor: ThemeManager.warning
                    contentColorHovered: ThemeManager.contrast
                    text: qsTr("Review")
                    onClicked: conflictPopup.start()
                }
            }

            StyledTextField /* Installed Search */
            {
                id: installedSearch
                Layout.fillWidth: true
                placeholderText: qsTr("Search")
                iconSourceEmpty: "../../rsc/icons/search.svg"
                onTextChanged: root._installed.searchText = text
            }

            Separator {}

            Item
            {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView
                {
                    id: modList
                    objectName: "modsInstalledList"
                    anchors.fill: parent
                    clip: true
                    spacing: ThemeManager.contentSpacingPx
                    boundsBehavior: Flickable.StopAtBounds
                    cacheBuffer: 600
                    model: root._installed

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    add: Transition
                    {
                        ParallelAnimation
                        {
                            StyledNumberAnimation { property: "opacity"; from: 0; to: 1 }
                            StyledNumberAnimation { property: "x"; from: 24; to: 0 }
                        }
                    }

                    remove: Transition
                    {
                        ParallelAnimation
                        {
                            StyledNumberAnimation { property: "opacity"; from: 1; to: 0 }
                            StyledNumberAnimation { property: "x"; to: -18 }
                        }
                    }

                    displaced: Transition { StyledNumberAnimation { properties: "x,y" } }

                    delegate: Item
                    {
                        id: modCell
                        required property int index
                        required property string fileName
                        required property string displayName
                        required property string version
                        required property string author
                        required property string iconUrl
                        required property bool modEnabled
                        required property bool hasUpdate
                        required property bool conflict
                        required property string latestVersionName

                        width: modList.width - (modList.contentHeight > modList.height ? 12 : 0)
                        implicitHeight: modRow.implicitHeight
                        height: implicitHeight

                        InstalledModRow
                        {
                            id: modRow
                            anchors.fill: parent
                            displayName: modCell.displayName
                            version: modCell.version
                            author: modCell.author
                            iconUrl: modCell.iconUrl
                            modEnabled: modCell.modEnabled
                            hasUpdate: modCell.hasUpdate
                            conflict: modCell.conflict
                            latestVersionName: modCell.latestVersionName

                            onDetailsRequested: root._openModDetails(root._installed.modAt(modCell.index), true)
                            onToggleRequested: (enable) => modManager.setModEnabled(modCell.fileName, enable)
                            onUpdateRequested: modManager.updateMod(modCell.fileName)
                            onDeleteRequested: modManager.deleteMod(modCell.fileName)
                        }
                    }
                }

                EmptyState /* Empty State */
                {
                    anchors.centerIn: parent
                    visible: modList.count === 0
                    iconSource: installedSearch.text.length > 0 ? "../../rsc/icons/search.svg"
                                                                : "../../rsc/icons/puzzle.svg"
                    message: installedSearch.text.length > 0 ? qsTr("No matching %1").arg(root.contentPluralLower)
                                                             : qsTr("No %1 installed").arg(root.contentPluralLower)
                }
            }
        }

        //-------------------------------------------------------------------
        // Browser View
        //-------------------------------------------------------------------
        StyledColumnLayout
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

            Behavior on x
            {
                enabled: !root._skipBrowserSlide
                StyledNumberAnimation {}
            }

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
                    onClicked: root._closeBrowser()
                }

                Crumb
                {
                    text: root.contentPlural
                    onActivated: root._closeBrowser()
                }

                CrumbSeparator {}

                Crumb
                {
                    current: true
                    text: root.browsingModpacks ? qsTr("Modpacks") : qsTr("Browse")
                }

                HorizontalSpacer {}

                StyledText /* Result Count */
                {
                    text: root._browser.totalHits > 0 ? qsTr("%1 results").arg(root._browser.totalHits) : ""
                    color: ThemeManager.contrastDull
                    font.pixelSize: 12
                }
            }

            StyledRowLayout /* Source, Search, Type, Server-Side, Hide Installed & Category Filter */
            {
                Layout.fillWidth: true
                spacing: ThemeManager.contentSpacingPx

                Rectangle /* Source Switch */
                {
                    objectName: "modsSourceSwitch"
                    visible: root.curseForgeAvailable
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

                        SegmentButton
                        {
                            objectName: "modsSourceModrinth"
                            text: "Modrinth"
                            selected: root._browser.source !== "curseforge"
                            onClicked: root._browser.source = "modrinth"
                        }

                        SegmentButton
                        {
                            objectName: "modsSourceCurseForge"
                            text: "CurseForge"
                            selected: root._browser.source === "curseforge"
                            onClicked: root._browser.source = "curseforge"
                        }
                    }
                }

                StyledTextField
                {
                    id: browserSearch
                    objectName: "modsBrowserSearch"
                    Layout.fillWidth: true
                    placeholderText: qsTr("Search")
                    enabled: root.networkOnline
                    iconSourceEmpty: "../../rsc/icons/search.svg"
                    onTextChanged: browserSearchDebounce.restart()
                }

                IconButton /* Mods Type */
                {
                    objectName: "modsTypeModsButton"
                    visible: root.modpacksSupported
                    implicitWidth: ThemeManager.fieldHeightPx
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    active: !root.browsingModpacks
                    iconSource: "../../rsc/icons/puzzle.svg"
                    toolTipText: root.contentPlural
                    onClicked: root._browser.modpacks = false
                }

                IconButton /* Modpacks Type */
                {
                    objectName: "modsTypeModpacksButton"
                    visible: root.modpacksSupported
                    implicitWidth: ThemeManager.fieldHeightPx
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    active: root.browsingModpacks
                    iconSource: "../../rsc/icons/layers.svg"
                    toolTipText: qsTr("Modpacks")
                    onClicked: root._browser.modpacks = true
                }

                Item /* Server-Side Filter Chip */
                {
                    id: serverSideChipWrap
                    visible: !root.browsingModpacks
                    implicitWidth: serverSideChip.implicitWidth
                    implicitHeight: ThemeManager.fieldHeightPx

                    readonly property bool modrinthSource: root._browser.source !== "curseforge"
                    readonly property bool filterActive: modrinthSource && root._browser.serverSideOnly

                    HoverHandler { id: serverSideHover }

                    Button
                    {
                        id: serverSideChip
                        objectName: "modsServerSideChip"
                        anchors.fill: parent
                        visible: serverSideChipWrap.visible
                        enabled: root.networkOnline && serverSideChipWrap.modrinthSource
                        property bool active: serverSideChipWrap.filterActive
                        opacity: enabled ? 1.0 : 0.4
                        implicitWidth: serverSideContent.implicitWidth + 18
                        implicitHeight: ThemeManager.fieldHeightPx
                        padding: 0
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus
                        onClicked:
                        {
                            browserSearchDebounce.stop()
                            root._browser.searchText = browserSearch.text
                            root._browser.serverSideOnly = !root._browser.serverSideOnly
                        }

                        Behavior on opacity { StyledNumberAnimation {} }

                        background: Rectangle
                        {
                            radius: ThemeManager.innerRadiusPx
                            color: serverSideChip.active ? ThemeManager.primaryFill
                                 : serverSideChip.enabled && (serverSideChip.hovered || serverSideChip.down) ? ThemeManager.surface2
                                 : "transparent"
                            border.width: ThemeManager.borderWidthPx
                            border.color: serverSideChip.active ? ThemeManager.primary0 : ThemeManager.surface3

                            Behavior on color { StyledColorAnimation {} }
                            Behavior on border.color { StyledColorAnimation {} }
                        }

                        contentItem: Item
                        {
                            implicitWidth: serverSideContent.implicitWidth
                            implicitHeight: serverSideContent.implicitHeight

                            StyledRowLayout
                            {
                                id: serverSideContent
                                anchors.centerIn: parent
                                spacing: 6

                                SvgIcon
                                {
                                    Layout.alignment: Qt.AlignVCenter
                                    size: 14
                                    source: "../../rsc/icons/globe.svg"
                                    color: serverSideChip.active ? ThemeManager.primary1
                                         : serverSideChip.enabled && serverSideChip.hovered ? ThemeManager.contrast
                                         : ThemeManager.contrastDull
                                }

                                StyledText
                                {
                                    Layout.alignment: Qt.AlignVCenter
                                    text: qsTr("Server-side")
                                    font.pixelSize: 12
                                    color: serverSideChip.active ? ThemeManager.primary1
                                         : serverSideChip.enabled && serverSideChip.hovered ? ThemeManager.contrast
                                         : ThemeManager.contrastDull
                                }
                            }
                        }
                    }

                    StyledToolTip
                    {
                        objectName: "modsServerSideToolTip"
                        visible: serverSideHover.hovered
                        text: !serverSideChipWrap.modrinthSource ? qsTr("Server-side filtering is only available on Modrinth")
                            : root._browser.serverSideOnly ? qsTr("Showing server-compatible %1 only").arg(root.contentPluralLower)
                            : qsTr("Showing all %1 (including client-only)").arg(root.contentPluralLower)
                    }
                }

                IconButton /* Hide Installed Chip */
                {
                    objectName: "modsHideInstalledChip"
                    visible: !root.browsingModpacks
                    implicitWidth: ThemeManager.fieldHeightPx
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    active: root.hideInstalledInBrowser
                    iconSource: "../../rsc/icons/eyeOff.svg"
                    toolTipText: root.hideInstalledInBrowser ? qsTr("Show installed") : qsTr("Hide installed")
                    onClicked: root.hideInstalledInBrowser = !root.hideInstalledInBrowser
                }

                CategoryFilterButton
                {
                    objectName: "modsCategoryFilterButton"
                    namePrefix: "mods"
                    implicitHeight: ThemeManager.fieldHeightPx
                    enabled: root.networkOnline
                    categories: root._browser.categories
                    selected: root._browser.selectedCategories
                    loading: root._browser.categoriesLoading
                    onOpening: root._browser.fetchCategories()
                    onCategoryToggled: (name) => root._browser.toggleCategory(name)
                    onClearRequested: root._browser.clearCategories()
                }
            }

            Flow /* Active Category Chips */
            {
                Layout.fillWidth: true
                visible: root._browser.selectedCategories.length > 0
                spacing: 6

                Repeater
                {
                    model: root._browser.selectedCategories

                    delegate: Button
                    {
                        id: categoryChip
                        required property string modelData

                        implicitHeight: 24
                        leftPadding: 10
                        rightPadding: 8
                        topPadding: 0
                        bottomPadding: 0
                        hoverEnabled: true
                        focusPolicy: Qt.NoFocus
                        onClicked: root._browser.toggleCategory(categoryChip.modelData)

                        background: Rectangle
                        {
                            radius: height / 2
                            color: ThemeManager.primaryFill
                            border.width: ThemeManager.borderWidthPx
                            border.color: categoryChip.hovered ? ThemeManager.primary1 : ThemeManager.primary0

                            Behavior on border.color { StyledColorAnimation {} }
                        }

                        contentItem: RowLayout
                        {
                            spacing: 6

                            StyledText
                            {
                                Layout.alignment: Qt.AlignVCenter
                                text: root._browser.categoryDisplayName(categoryChip.modelData)
                                font.pixelSize: 11
                            }

                            SvgIcon
                            {
                                Layout.alignment: Qt.AlignVCenter
                                size: 10
                                source: "../../rsc/icons/cross.svg"
                                color: categoryChip.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
                            }
                        }

                        StyledToolTip
                        {
                            visible: categoryChip.hovered
                            text: qsTr("Remove filter")
                        }
                    }
                }
            }

            Separator {}

            Item
            {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView
                {
                    id: resultList
                    objectName: "modsBrowserList"
                    anchors.fill: parent
                    clip: true
                    spacing: ThemeManager.contentSpacingPx
                    boundsBehavior: Flickable.StopAtBounds
                    cacheBuffer: 240
                    reuseItems: true
                    model: root._browser

                    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

                    add: Transition
                    {
                        ParallelAnimation
                        {
                            StyledNumberAnimation { property: "opacity"; from: 0; to: 1 }
                            StyledNumberAnimation { property: "x"; from: 24; to: 0 }
                        }
                    }

                    displaced: Transition { StyledNumberAnimation { properties: "x,y" } }

                    //Loads the next page near the end of the list
                    onContentYChanged:
                    {
                        if(root.networkOnline && root._browser.hasMore && !root._browser.loading
                           && contentY + height > contentHeight - 240)
                            root._browser.loadMore()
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
                        required property string source
                        required property string websiteUrl
                        required property bool downloadable
                        readonly property bool installed: !root.browsingModpacks && root._isInstalled(resultCell.projectId)
                        readonly property bool hiddenByFilter: root.hideInstalledInBrowser && installed

                        width: resultList.width - (resultList.contentHeight > resultList.height ? 12 : 0)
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
                            downloadToolTip: root.browsingModpacks ? qsTr("Install modpack") : qsTr("Download")

                            onDetailsRequested: root._openModDetails(root._browser.projectAt(resultCell.index), false)
                            onOpenPageRequested: Qt.openUrlExternally(root._projectUrl(root._browser.projectAt(resultCell.index)))
                            onDownloadRequested:
                            {
                                const project = root._browser.projectAt(resultCell.index)
                                if(root.browsingModpacks) root._confirmModpack(project)
                                else root._download(project)
                            }
                        }
                    }
                }

                EmptyState /* Empty, Loading & Offline States */
                {
                    readonly property bool _allHidden: root.hideInstalledInBrowser && resultList.count > 0

                    anchors.centerIn: parent
                    visible: resultList.count === 0
                             || (root.hideInstalledInBrowser && !root._browser.loading && root._browserVisibleCount() === 0)
                    spinning: root._browser.loading
                    iconSource: !root.networkOnline ? "../../rsc/icons/plug.svg"
                              : root._browser.loading ? "../../rsc/icons/refresh.svg"
                              : _allHidden ? "../../rsc/icons/eyeOff.svg"
                              : "../../rsc/icons/search.svg"
                    message: !root.networkOnline ? qsTr("Offline")
                           : root._browser.loading ? qsTr("Searching…")
                           : _allHidden ? qsTr("All loaded results are installed")
                           : qsTr("No %1 found").arg(root._browseNounLower)
                }
            }
        }

        //-------------------------------------------------------------------
        // Details View
        //-------------------------------------------------------------------
        StyledColumnLayout
        {
            id: detailsView
            objectName: "modsDetailsView"
            width: viewport.width - ThemeManager.contentSpacingPx * 4
            height: viewport.height - ThemeManager.contentSpacingPx * 4
            y: ThemeManager.contentSpacingPx * 2
            x: ThemeManager.contentSpacingPx * 2
               + (root.activeView === root.detailsViewIndex ? 0 : viewport.width)

            Behavior on x { StyledNumberAnimation {} }

            StyledRowLayout /* Back & Breadcrumb */
            {
                Layout.fillWidth: true
                spacing: 6

                IconButton /* Back */
                {
                    objectName: "modsDetailsBackButton"
                    iconSize: 18
                    iconRotation: 180
                    iconSource: "../../rsc/icons/chevron.svg"
                    toolTipText: qsTr("Back")
                    onClicked: root._closeModDetails()
                }

                Crumb
                {
                    text: root.contentPlural
                    onActivated: root._goHome()
                }

                CrumbSeparator {}

                Crumb /* Only when opened from the browser */
                {
                    text: root.detailsReturnView === root.browserViewIndex ? qsTr("Browse") : ""
                    onActivated: root._closeModDetails()
                }

                CrumbSeparator
                {
                    text: root.detailsReturnView === root.browserViewIndex ? "›" : ""
                }

                Crumb
                {
                    Layout.fillWidth: true
                    current: true
                    text: root._detailTitle()
                }
            }

            StyledRowLayout /* Summary & Actions */
            {
                Layout.fillWidth: true
                Layout.topMargin: 4
                spacing: ThemeManager.contentSpacingPx * 1.5

                ServerIcon
                {
                    Layout.preferredWidth: 56
                    Layout.preferredHeight: 56
                    Layout.alignment: Qt.AlignTop
                    source: String((root._selectedMod || {}).iconUrl || "")
                    serverName: root._detailTitle()
                    font.pixelSize: 20
                }

                StyledColumnLayout /* Title, Author & Meta */
                {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    spacing: 3

                    StyledRowLayout
                    {
                        Layout.fillWidth: true
                        spacing: 8

                        StyledText /* Title */
                        {
                            Layout.fillWidth: true
                            Layout.maximumWidth: implicitWidth
                            text: root._detailTitle()
                            font.pixelSize: 18
                        }

                        Rectangle /* Installed Badge */
                        {
                            Layout.alignment: Qt.AlignVCenter
                            visible: root._detailDownloaded()
                            implicitWidth: installedLabel.implicitWidth + 14
                            implicitHeight: 18
                            radius: implicitHeight / 2
                            color: ThemeManager.goodFill

                            StyledText
                            {
                                id: installedLabel
                                anchors.centerIn: parent
                                text: qsTr("Installed")
                                font.pixelSize: 11
                                color: ThemeManager.good
                            }
                        }

                        HorizontalSpacer {}
                    }

                    StyledText /* Author */
                    {
                        Layout.fillWidth: true
                        text: root._detailAuthor()
                        color: ThemeManager.contrastDull
                        font.pixelSize: 12
                    }

                    StyledText /* Version, Categories & Downloads */
                    {
                        Layout.fillWidth: true
                        text: root._detailMeta()
                        color: ThemeManager.contrastDull
                        font.pixelSize: 11
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                    }

                    StyledText /* Installed File */
                    {
                        Layout.fillWidth: true
                        text: root._selectedModInstalled && root._selectedMod && root._selectedMod.fileName
                              ? root._selectedMod.fileName : ""
                        color: ThemeManager.contrastDull
                        font.pixelSize: 11
                        font.family: ThemeManager.monoFont
                        elide: Text.ElideMiddle
                    }
                }

                IconButton /* Download, or Install for modpacks */
                {
                    objectName: "modsDetailsDownloadButton"
                    Layout.alignment: Qt.AlignTop
                    visible: !root._detailDownloaded() && root._detailDownloadable()
                    enabled: root.networkOnline && root._detailProjectId().length > 0
                    iconSize: 18
                    iconSource: "../../rsc/icons/download.svg"
                    toolTipText: root._selectedModIsModpack ? qsTr("Install modpack") : qsTr("Download")
                    onClicked: root._downloadSelectedMod()
                }

                IconButton /* Open Project Page; the only way when downloads are blocked */
                {
                    objectName: "modsDetailsOpenPageButton"
                    Layout.alignment: Qt.AlignTop
                    enabled: root._projectUrl(root._selectedMod).length > 0
                    iconSize: root._detailDownloadable() ? 16 : 18
                    iconSource: "../../rsc/icons/externalLink.svg"
                    toolTipText: root._detailDownloadable() || root._detailDownloaded()
                                 ? qsTr("Open on %1").arg(root._detailSourceLabel())
                                 : qsTr("The author requires downloading from CurseForge")
                    onClicked: Qt.openUrlExternally(root._projectUrl(root._selectedMod))
                }
            }

            Separator {}

            Item /* Description */
            {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ScrollView
                {
                    id: detailsScroll
                    anchors.fill: parent
                    visible: root._detailHtmlText.length > 0
                    clip: true
                    contentWidth: availableWidth
                    ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
                    ScrollBar.vertical.policy: ScrollBar.AsNeeded

                    StyledText
                    {
                        width: Math.max(1, detailsScroll.availableWidth)
                        text: root._detailHtmlText
                        textFormat: Text.RichText
                        linkColor: ThemeManager.primary1
                        font.pixelSize: 14
                        font.weight: Font.Normal
                        lineHeight: 1.2
                        wrapMode: Text.WordWrap
                        elide: Text.ElideNone
                        onLinkActivated: (link) => Qt.openUrlExternally(link)
                    }
                }

                EmptyState /* Loading, Offline & Empty States */
                {
                    anchors.centerIn: parent
                    visible: root._detailHtmlText.length === 0
                    spinning: root._selectedModDetailsLoading
                    iconSource: root._selectedModDetailsLoading ? "../../rsc/icons/refresh.svg"
                              : root._selectedModOffline ? "../../rsc/icons/plug.svg"
                              : "../../rsc/icons/fileText.svg"
                    message: root._selectedModDetailsLoading ? qsTr("Loading description…")
                           : root._selectedModOffline ? qsTr("Offline")
                           : qsTr("No description")
                }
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
        anchors.margins: ThemeManager.contentSpacingPx * 2
        z: 10
        manager: modManager
        contentPlural: root.contentPlural
        contentPluralLower: root.contentPluralLower
    }
}
