//---------------------------------------------------------------------------
// Filename: SettingsTabFrame.qml
// Author: Charles Bassani
// Description: Settings tab layout of cards whose edits are staged until saved
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root
    default property alias cards: column.data

    //Saved and discarded with the other tabs; see UnsavedEdits.qml
    property var changes: []
    property bool valid: true
    property string validationMessage
    property bool saveFailed: false
    property string failure
    readonly property bool dirty: changes.length > 0
    readonly property string problem: !valid ? validationMessage : saveFailed ? failure : ""

    signal saveRequested()
    signal revertRequested()

    function save() {
        saveRequested()
        return !saveFailed
    }

    function revert() {
        saveFailed = false
        revertRequested()
    }

    function fail(reason) {
        failure = reason
        saveFailed = true
    }

    //Puts the old values back when they can't be written
    function commit(settings, values, writer) {
        let previous = {}
        for(let key in values) { previous[key] = settings[key]; settings[key] = values[key] }
        if(!writer()) {
            for(let key in previous) settings[key] = previous[key]
            fail(qsTr("Couldn't save %1. Your edits are kept.").arg(root.changes.join(", ")))
            return false
        }
        saveFailed = false
        return true
    }

    data: ScrollView {
        id: scroll
        anchors.fill: parent
        contentWidth: availableWidth
        clip: true

        StyledColumnLayout {
            id: column
            width: scroll.availableWidth
            spacing: ThemeManager.contentSpacingPx * 1.5
        }
    }
}
