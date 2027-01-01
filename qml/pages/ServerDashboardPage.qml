//---------------------------------------------------------------------------
// Filename: ServerDashboardPage.qml
// Author: Charles Bassani
// Description: Server dashboard
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property bool headerIconHidden: false
    readonly property alias headerIcon: header.iconItem

    readonly property UnsavedEdits edits: unsavedEdits    //Checked before leaving the page
    readonly property int activeTab: tabStack.currentIndex

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property ServerInfoTab _generalEditor: null

    //Mods or Plugins only for flavors that load add-ons; built here so the
    //tab buttons and the stack share the same indices
    readonly property string _contentDir: root.server.flavorInfo.contentDirName
    readonly property var _tabs:
    {
        let tabs = [
            { name: qsTr("General"), icon: "../../rsc/icons/home.svg", component: generalTab },
            { name: qsTr("Console"), icon: "../../rsc/icons/terminal.svg", component: consoleTab },
            { name: qsTr("Players"), icon: "../../rsc/icons/users.svg", component: playersTab },
            { name: qsTr("Properties"), icon: "../../rsc/icons/sliders.svg", component: propertiesTab },
            { name: qsTr("Files"), icon: "../../rsc/icons/folder.svg", component: filesTab }
        ]
        if(_contentDir.length > 0)
        {
            tabs.push({ name: _contentDir === "plugins" ? qsTr("Plugins") : qsTr("Mods"),
                        icon: "../../rsc/icons/puzzle.svg", component: modsTab })
        }
        return tabs
    }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _isTabActive(component)
    {
        const current = root._tabs[tabStack.currentIndex]
        return current ? current.component === component : false
    }

    function _confirmSaved(changes)
    {
        //A name shows up right away; everything else is read when the server starts
        const waits = changes.some(change => change !== qsTr("Name"))
        const running = root.server.status === Server.RUNNING
                        || root.server.status === Server.STARTING
                        || root.server.status === Server.STOPPING
        NotificationManager.show(waits && running ? qsTr("Saved. Restart to apply.") : qsTr("Saved."), "good")
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ServerManager
        function onServerActionFinished(id, action, success, message)
        {
            //The save confirmation covers these when they work
            if(success && (action === "rename" || action === "java")) return
            if(id === root.server.id) NotificationManager.show(message, success ? "good" : "bad")
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerPropertiesModel /* One copy, so General and Properties always agree */
    {
        id: serverProperties
        objectName: "dashboardProperties"
        server: root.server
    }

    QtObject
    {
        id: propertiesEditor
        readonly property var changes: serverProperties.editedLabels
        readonly property bool valid: true
        readonly property string problem: serverProperties.errorText
        function save() { return serverProperties.save() }
        function revert() { serverProperties.revert() }
    }

    UnsavedEdits
    {
        id: unsavedEdits
        objectName: "dashboardEdits"
        editors: [root._generalEditor, propertiesEditor]
        onSaved: (changes) => root._confirmSaved(changes)
    }

    Rectangle { anchors.fill: parent; color: ThemeManager.surface0 }

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        ServerDashboardHeader
        {
            id: header
            Layout.fillWidth: true
            server: root.server
            tabs: root._tabs
            currentIndex: tabStack.currentIndex
            iconHidden: root.headerIconHidden
            onTabSelected: (index) => tabStack.currentIndex = index
        }

        //Cards sit straight on the page; the tab bar says where you are
        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            PageColumn
            {
                //Tabs load on first visit and stay alive, keeping drafts and scroll positions
                StackLayout
                {
                    id: tabStack
                    objectName: "dashboardTabStack"
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Repeater
                    {
                        model: root._tabs
                        Loader
                        {
                            id: tabLoader
                            required property var modelData
                            required property int index
                            active: false
                            sourceComponent: modelData.component

                            //Load on first visit, then stay loaded
                            function activateIfCurrent() { if(tabStack.currentIndex === index) active = true }
                            Component.onCompleted: activateIfCurrent()
                            Connections
                            {
                                target: tabStack
                                function onCurrentIndexChanged() { tabLoader.activateIfCurrent() }
                            }
                        }
                    }
                }

                SaveBar { edits: unsavedEdits }
            }
        }
    }

    Component
    {
        id: generalTab
        ServerInfoTab
        {
            server: root.server
            propertiesModel: serverProperties
            onSaveRequested: unsavedEdits.save()
            Component.onCompleted: root._generalEditor = this
        }
    }

    Component { id: consoleTab; ServerConsoleTab { server: root.server; active: root.visible && root._isTabActive(consoleTab) } }
    Component { id: propertiesTab; ServerPropertiesTab { propertiesModel: serverProperties } }
    Component { id: playersTab; ServerPlayersTab { server: root.server } }
    Component { id: filesTab; ServerFilesTab { server: root.server; active: root.visible && root._isTabActive(filesTab) } }
    Component { id: modsTab; ServerModsTab { server: root.server } }
}
