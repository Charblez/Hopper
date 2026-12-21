//---------------------------------------------------------------------------
// Filename: SettingsTabFrame.qml
// Author: Charles Bassani
// Description: Settings tab layout with staged Revert / Save handling
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

Item {
    id: root
    default property alias fields: form.data
    property string title
    property string description
    property bool dirty: false
    property bool valid: true
    property string validationMessage
    property string feedback
    property bool saveFailed: false
    signal saveRequested()
    signal revertRequested()

    function commit(settings, values, writer) {
        let previous = {}
        for(let key in values) { previous[key] = settings[key]; settings[key] = values[key] }
        if(!writer()) {
            for(let key in previous) settings[key] = previous[key]
            saveFailed = true
            feedback = qsTr("Could not save settings. Your edits are kept; try again.")
            return false
        }
        saveFailed = false
        feedback = qsTr("Settings saved.")
        return true
    }

    data: ColumnLayout {
        anchors.fill: parent
        spacing: 16
        TabHeader {
            title: root.title
            description: root.description
        }
        ScrollView {
            id: scroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ColumnLayout {
                id: form
                width: scroll.availableWidth
                spacing: 12
            }
        }
        Separator { Layout.fillWidth: true }
        RowLayout {
            Layout.fillWidth: true
            StyledButton {
                text: qsTr("Revert changes")
                secondary: true
                enabled: root.dirty || root.saveFailed
                onClicked: {
                    root.revertRequested()
                    root.feedback = ""
                    root.saveFailed = false
                }
            }

            HorizontalSpacer {}
            StyledText {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                horizontalAlignment: Text.AlignRight
                color: !root.valid || root.saveFailed ? ThemeManager.bad : ThemeManager.contrastDull
                text: !root.valid ? root.validationMessage
                      : root.dirty && !root.saveFailed ? qsTr("Unsaved changes") : root.feedback
            }
            StyledButton {
                text: qsTr("Save changes")
                enabled: (root.dirty || root.saveFailed) && root.valid
                onClicked: root.saveRequested()
            }
        }
    }
}
