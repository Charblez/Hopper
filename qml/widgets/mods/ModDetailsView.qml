//---------------------------------------------------------------------------
// Filename: ModDetailsView.qml
// Author: Charles Bassani
// Description: Project page of one mod, plugin or modpack; the full
//              description is fetched when the view opens
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import "ModHtml.js" as ModHtml
import "ModProject.js" as ModProject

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
    property bool networkOnline: false
    property bool openedFromBrowser: false
    property string contentSingular: qsTr("Mod")
    property string contentPlural: qsTr("Mods")

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property var _project: ({})
    property bool _installed: false
    property bool _modpack: false
    property bool _loading: false
    property bool _offline: false

    readonly property string _title: String(_project.title || _project.displayName || _project.fileName
                                            || root.contentSingular)
    readonly property string _html: _descriptionHtml()

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal backRequested()
    signal homeRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function show(project, installed, modpack)
    {
        clearTimer.stop()
        root._project = project
        root._installed = installed
        root._modpack = modpack
        root._offline = !root.networkOnline
        root._loading = false

        const key = root._projectKey()
        if(key.length > 0 && root.networkOnline)
        {
            root._loading = true
            root.browser.fetchProjectDetails(key, String(project.source || "modrinth"))
        }
    }

    function clear()
    {
        clearTimer.stop()
        root._project = ({})
        root._installed = false
        root._modpack = false
        root._loading = false
        root._offline = false
    }

    //Keeps the content while the view slides out
    function clearAfterSlide()
    {
        root._loading = false
        clearTimer.restart()
    }

    function _projectKey()
    {
        return String(root._project.projectId || root._project.slug || "").trim()
    }

    //CurseForge pages arrive as HTML, Modrinth ones as Markdown; the short
    //summary fills in until the full page is loaded
    function _descriptionHtml()
    {
        const html = String(root._project.bodyHtml || "").trim()
        if(html.length > 0) return ModHtml.fromHtml(html)
        return ModHtml.fromMarkdown(String(root._project.body || root._project.description || "").trim())
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.browser

        function onProjectDetailsReady(projectIdOrSlug, details)
        {
            const key = root._projectKey()
            if(key.length === 0 || projectIdOrSlug !== key) return

            root._loading = false
            root._project = Object.assign({}, root._project, details)
        }

        function onErrorOccurred() { root._loading = false }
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
        id: clearTimer
        interval: 220
        onTriggered: root.clear()
    }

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
            onClicked: root.backRequested()
        }

        ModCrumb
        {
            text: root.contentPlural
            onActivated: root.homeRequested()
        }

        ModCrumbSeparator {}

        ModCrumb /* Only when opened from the browser */
        {
            text: root.openedFromBrowser ? qsTr("Browse") : ""
            onActivated: root.backRequested()
        }

        ModCrumbSeparator
        {
            text: root.openedFromBrowser ? "›" : ""
        }

        ModCrumb
        {
            Layout.fillWidth: true
            current: true
            text: root._title
        }
    }

    ModDetailsHeader
    {
        Layout.fillWidth: true
        Layout.topMargin: 4
        installer: root.installer
        project: root._project
        title: root._title
        installed: root._installed
        modpack: root._modpack
        networkOnline: root.networkOnline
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
            visible: root._html.length > 0
            clip: true
            contentWidth: availableWidth
            ScrollBar.horizontal.policy: ScrollBar.AlwaysOff
            ScrollBar.vertical.policy: ScrollBar.AsNeeded

            StyledText
            {
                width: Math.max(1, detailsScroll.availableWidth)
                text: root._html
                textFormat: Text.RichText
                linkColor: ThemeManager.primary1
                font.pixelSize: 14
                font.weight: Font.Normal
                lineHeight: 1.2
                wrapMode: Text.WordWrap
                elide: Text.ElideNone
                onLinkActivated: (link) => ModProject.openUrl(link)
            }
        }

        ModEmptyState /* Loading, Offline & Empty States */
        {
            anchors.centerIn: parent
            visible: root._html.length === 0
            spinning: root._loading
            iconSource: root._loading ? "../../rsc/icons/refresh.svg"
                      : root._offline ? "../../rsc/icons/plug.svg"
                      : "../../rsc/icons/fileText.svg"
            message: root._loading ? qsTr("Loading description…")
                   : root._offline ? qsTr("Offline")
                   : qsTr("No description")
        }
    }
}
