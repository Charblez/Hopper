//---------------------------------------------------------------------------
// Filename: ServerInfoTab.qml
// Author: Charles Bassani
// Description: General server overview and quick configuration
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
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
    required property ServerPropertiesModel propertiesModel

    //Saved and discarded with the rest of the page; see UnsavedEdits.qml.
    //The MOTD belongs to propertiesModel, so it isn't listed here.
    readonly property var changes: (_nameDirty ? [qsTr("Name")] : []).concat(javaCard.changes)
    readonly property bool valid: (!_nameDirty || _nameValid) && javaCard.valid
    readonly property string problem: _nameDirty && !_nameValid ? qsTr("Name is empty or taken.")
                                      : !javaCard.valid ? javaCard.problem
                                      : _saveProblem

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property string _saveProblem: ""
    readonly property bool _wide: width >= 740
    readonly property bool _serverRunning: server.status === Server.RUNNING
                                           || server.status === Server.STARTING
                                           || server.status === Server.STOPPING

    readonly property bool _nameDirty: identityCard.name.trim() !== root.server.name
    readonly property bool _nameValid:
    {
        const trimmed = identityCard.name.trim()
        return trimmed.length > 0
               && (!ServerManager.serverListModel.containsName(trimmed)
                   || trimmed.toLowerCase() === root.server.name.toLowerCase())
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal saveRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function save()
    {
        let failed = []
        if(_nameDirty && !ServerManager.renameServer(root.server.id, identityCard.name)) failed.push(qsTr("Name"))
        if(javaCard.changes.length > 0 && !javaCard.save()) failed.push(qsTr("Java"))
        _saveProblem = failed.length > 0 ? qsTr("Couldn't save: %1").arg(failed.join(", ")) : ""
        return failed.length === 0
    }

    function revert()
    {
        _saveProblem = ""
        identityCard.name = root.server.name
        javaCard.restore()
    }

    function _loadMotd()
    {
        identityCard.motd = root.propertiesModel.value("motd")
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.propertiesModel
        function onLoaded() { root._loadMotd() }
        function onDirtyChanged() { if(!root.propertiesModel.dirty) root._loadMotd() }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverInfoTab"
    Component.onCompleted: _loadMotd()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ScrollView
    {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width
            spacing: ThemeManager.contentSpacingPx * 1.5

            GridLayout /* Server List Preview + Overview */
            {
                Layout.fillWidth: true
                columns: root._wide ? 2 : 1
                columnSpacing: ThemeManager.contentSpacingPx * 1.5
                rowSpacing: ThemeManager.contentSpacingPx * 1.5

                ServerIdentityCard
                {
                    id: identityCard
                    objectName: "motdCard"
                    Layout.fillHeight: root._wide
                    Layout.preferredWidth: root._wide ? 7 : 1
                    wide: root._wide
                    server: root.server
                    propertiesModel: root.propertiesModel
                    onNameAccepted: if(root._nameDirty && root._nameValid) root.saveRequested()
                }

                ServerOverviewCard
                {
                    Layout.fillHeight: root._wide
                    Layout.preferredWidth: root._wide ? 5 : 1
                    wide: root._wide
                    server: root.server
                    propertiesModel: root.propertiesModel
                }
            }

            GridLayout /* Java & Memory + Network & Access */
            {
                Layout.fillWidth: true
                columns: root._wide ? 2 : 1
                columnSpacing: ThemeManager.contentSpacingPx * 1.5
                rowSpacing: ThemeManager.contentSpacingPx * 1.5

                ServerJavaCard
                {
                    id: javaCard
                    Layout.fillHeight: root._wide
                    Layout.preferredWidth: 1
                    wide: root._wide
                    server: root.server
                }

                ServerNetworkCard
                {
                    Layout.fillHeight: root._wide
                    Layout.preferredWidth: 1
                    wide: root._wide
                    server: root.server
                    propertiesModel: root.propertiesModel
                }
            }

            ServerDangerZone
            {
                Layout.fillWidth: true
                server: root.server
                serverRunning: root._serverRunning
            }

            Item { implicitHeight: ThemeManager.contentSpacingPx }
        }
    }
}
