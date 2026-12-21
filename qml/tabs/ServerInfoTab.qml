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

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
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

    readonly property bool _hasUnsavedChanges: _nameDirty || motdProperties.dirty || javaCard.dirty
    readonly property bool _canSaveAll: (!_nameDirty || _nameValid) && (!javaCard.dirty || javaCard.valid)
    readonly property string _dirtySummary:
    {
        let parts = []
        if(_nameDirty) parts.push(qsTr("Name"))
        if(motdProperties.dirty) parts.push(qsTr("MOTD"))
        if(javaCard.dirty) parts.push(qsTr("Java"))
        return parts.length > 0 ? qsTr("Unsaved changes: %1").arg(parts.join(", ")) : ""
    }
    readonly property bool _hasProblem: !_canSaveAll || motdProperties.errorText.length > 0

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function showFeedback(message, success)
    {
        NotificationManager.show(message, success ? "good" : "bad")
    }

    function saveAll()
    {
        let ok = true
        if(_nameDirty && _nameValid && !ServerManager.renameServer(root.server.id, identityCard.name)) ok = false
        if(motdProperties.dirty && !motdProperties.save()) ok = false
        if(javaCard.dirty && javaCard.valid && !javaCard.save()) ok = false
        if(ok)
        {
            showFeedback(root._serverRunning
                         ? qsTr("Saved. Restart to apply.")
                         : qsTr("Saved."), true)
        }
    }

    function revertAll()
    {
        identityCard.name = root.server.name
        if(motdProperties.dirty) motdProperties.revert()
        if(javaCard.dirty) javaCard.restore()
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
            if(id === root.server.id) root.showFeedback(message, success)
        }
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerPropertiesModel
    {
        id: motdProperties
        objectName: "motdProperties"
        server: root.server
        onLoaded: identityCard.motd = value("motd")
        onDirtyChanged: if(!dirty) identityCard.motd = value("motd")
    }

    StyledColumnLayout
    {
        anchors.fill: parent
        spacing: ThemeManager.contentSpacingPx

        ScrollView
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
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
                        propertiesModel: motdProperties
                        onNameAccepted: if(root._nameDirty && root._nameValid) root.saveAll()
                    }

                    ServerOverviewCard
                    {
                        Layout.fillHeight: root._wide
                        Layout.preferredWidth: root._wide ? 5 : 1
                        wide: root._wide
                        server: root.server
                        propertiesModel: motdProperties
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
                        propertiesModel: motdProperties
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

        SaveBar /* Visible only when changes are pending */
        {
            Layout.fillWidth: true
            visible: root._hasUnsavedChanges || motdProperties.errorText.length > 0
            accent: root._hasProblem ? ThemeManager.bad : ThemeManager.primary0
            messageColor: root._hasProblem ? ThemeManager.bad : ThemeManager.contrast
            wrapMessage: true
            message: (root._nameDirty && !root._nameValid) ? qsTr("Name is empty or taken.")
                     : !javaCard.valid ? qsTr("Max memory must be ≥ min.")
                     : motdProperties.errorText.length > 0 ? motdProperties.errorText
                     : root._dirtySummary
            revertEnabled: root._hasUnsavedChanges
            saveEnabled: root._hasUnsavedChanges && root._canSaveAll
            onRevertRequested: root.revertAll()
            onSaveRequested: root.saveAll()
        }
    }
}
