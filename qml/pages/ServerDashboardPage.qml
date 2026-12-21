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

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //Mods or Plugins only for flavors that load add-ons; built here so the
    //tab buttons and the stack share the same indices
    readonly property string _contentDir: root.server.flavorInfo.contentDirName
    readonly property var _tabs:
    {
        let tabs = [
            { name: qsTr("General"), icon: "../../rsc/icons/home.svg", component: generalTab, wide: true },
            { name: qsTr("Console"), icon: "../../rsc/icons/terminal.svg", component: consoleTab, wide: true },
            { name: qsTr("Properties"), icon: "../../rsc/icons/sliders.svg", component: propertiesTab, wide: true },
            { name: qsTr("Files"), icon: "../../rsc/icons/folder.svg", component: filesTab, wide: false }
        ]
        if(_contentDir.length > 0)
        {
            tabs.push({ name: _contentDir === "plugins" ? qsTr("Plugins") : qsTr("Mods"),
                        icon: "../../rsc/icons/puzzle.svg", component: modsTab, wide: true })
        }
        return tabs
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle { anchors.fill: parent; color: ThemeManager.surface0 }

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        ServerDashboardHeader
        {
            Layout.fillWidth: true
            server: root.server
            tabs: root._tabs
            currentIndex: tabStack.currentIndex
            onTabSelected: (index) => tabStack.currentIndex = index
        }

        //Cards sit straight on the page; the tab bar says where you are
        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            //Tabs load on first visit and stay alive, keeping drafts and scroll positions
            StackLayout
            {
                id: tabStack
                objectName: "dashboardTabStack"
                anchors.fill: parent

                //General, Console, Properties and Mods share the same centred 1040px column; other tabs stay comfortably centered
                readonly property real sideInset: (root._tabs[tabStack.currentIndex] && root._tabs[tabStack.currentIndex].wide)
                                                  ? Math.max(0, (parent.width - 1040) / 2)
                                                  : Math.max(0, Math.min(100, (parent.width - 640) / 2))
                anchors.leftMargin: sideInset
                anchors.rightMargin: sideInset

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
        }
    }

    Component { id: generalTab; ServerInfoTab { server: root.server } }
    Component { id: consoleTab; ServerConsoleTab { server: root.server } }
    Component { id: propertiesTab; ServerPropertiesTab { server: root.server } }
    Component { id: filesTab; ServerFilesTab { server: root.server } }
    Component { id: modsTab; ServerModsTab { server: root.server } }
}
