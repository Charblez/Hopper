//---------------------------------------------------------------------------
// Filename: ClientPage.qml
// Author: Charles Bassani
// Description: One client: launching it, its settings, mods and files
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
    required property Client client

    readonly property UnsavedEdits edits: unsavedEdits    //Checked before leaving the page

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property ClientInfoTab _generalEditor: null

    readonly property bool _modded: root.client.flavorInfo.contentDirName.length > 0
    readonly property var _tabs:
    {
        let tabs = [{ name: qsTr("General"), icon: "../../rsc/icons/home.svg", component: generalTab }]
        if(_modded) tabs.push({ name: qsTr("Mods"), icon: "../../rsc/icons/puzzle.svg", component: modsTab })
        tabs.push({ name: qsTr("Files"), icon: "../../rsc/icons/folder.svg", component: filesTab })
        return tabs
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    UnsavedEdits
    {
        id: unsavedEdits
        objectName: "clientEdits"
        editors: [root._generalEditor]
        onSaved: NotificationManager.show(qsTr("Saved."), "good")
    }

    Rectangle { anchors.fill: parent; color: ThemeManager.surface0 }

    StyledColumnLayout
    {
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx

        InstanceHeader
        {
            Layout.fillWidth: true
            instance: root.client
            tabs: root._tabs
            currentIndex: tabStack.currentIndex
            onTabSelected: (index) => tabStack.currentIndex = index
            details: ClientActivity { client: root.client }
        }

        Item
        {
            Layout.fillWidth: true
            Layout.fillHeight: true

            PageColumn
            {
                PageTabStack
                {
                    id: tabStack
                    objectName: "clientTabStack"
                    tabs: root._tabs
                }

                SaveBar { edits: unsavedEdits }
            }
        }
    }

    Component
    {
        id: generalTab
        ClientInfoTab
        {
            client: root.client
            onSaveRequested: unsavedEdits.save()
            Component.onCompleted: root._generalEditor = this
        }
    }

    Component { id: modsTab; InstanceModsTab { instance: root.client } }
    Component { id: filesTab; InstanceFilesTab { instance: root.client } }
}
