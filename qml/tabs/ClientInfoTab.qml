//---------------------------------------------------------------------------
// Filename: ClientInfoTab.qml
// Author: Charles Bassani
// Description: General client settings: name, icon, Java and deletion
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
    required property Client client

    //Saved and discarded with the rest of the page; see UnsavedEdits.qml
    readonly property var changes: (_nameDirty ? [qsTr("Name")] : []).concat(javaCard.changes)
    readonly property bool valid: (!_nameDirty || _nameValid) && (javaCard.changes.length === 0 || javaCard.valid)
    readonly property string problem: _nameDirty && !_nameValid ? qsTr("Name is empty or taken.")
                                      : javaCard.changes.length > 0 && !javaCard.valid ? javaCard.problem
                                      : _saveProblem

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property string _saveProblem: ""
    readonly property bool _nameDirty: identityCard.name.trim() !== client.name
    readonly property bool _nameValid: controls.canRename(identityCard.name)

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
        if(_nameDirty && !controls.rename(identityCard.name)) failed.push(qsTr("Name"))
        if(javaCard.changes.length > 0 && !javaCard.save()) failed.push(qsTr("Java"))
        _saveProblem = failed.length > 0 ? qsTr("Couldn't save: %1").arg(failed.join(", ")) : ""
        return failed.length === 0
    }

    function revert()
    {
        _saveProblem = ""
        identityCard.name = client.name
        javaCard.restore()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "clientInfoTab"

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    InstanceControls
    {
        id: controls
        instance: root.client
    }

    ScrollView
    {
        anchors.fill: parent
        clip: true
        contentWidth: availableWidth

        StyledColumnLayout
        {
            width: parent.width
            spacing: ThemeManager.contentSpacingPx * 1.5

            ClientIdentityCard
            {
                id: identityCard
                client: root.client
                onNameAccepted: if(root._nameDirty && root._nameValid) root.saveRequested()
            }

            InstanceJavaCard
            {
                id: javaCard
                instance: root.client
                locked: root.client.busy
            }

            InstanceDangerZone
            {
                Layout.fillWidth: true
                instance: root.client
            }

            Item { implicitHeight: ThemeManager.contentSpacingPx }
        }
    }
}
