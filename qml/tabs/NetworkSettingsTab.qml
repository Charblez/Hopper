//---------------------------------------------------------------------------
// Filename: NetworkSettingsTab.qml
// Author: Charles Bassani
// Description: Stages and saves the network settings
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Layouts

SettingsTabFrame {
    id: root
    readonly property NetworkSettings settings: SettingsManager.networkSettings
    changes: Number(concurrency.text) !== settings.concurrentOperations ? [qsTr("Concurrent requests")] : []
    valid: concurrency.acceptableInput
    validationMessage: qsTr("Enter a whole number from 1 to 64.")
    function restore() { concurrency.text = settings.concurrentOperations }
    Component.onCompleted: restore()
    Connections {
        target: SettingsManager
        function onNetworkSettingsSaved() { root.restore() }
    }
    onRevertRequested: restore()
    onSaveRequested: {
        if(commit(settings, { concurrentOperations: Number(concurrency.text) },
                  function() { return SettingsManager.saveNetworkSettings() })) restore()
    }

    DashboardCard {
        title: qsTr("Downloads")
        iconSource: "../../rsc/icons/download.svg"

        SettingsField {
            label: qsTr("Concurrent requests")
            tooltip: qsTr("From 1 to 64; default 6. Saving updates the queue immediately. Active requests finish normally.")
            StyledTextField {
                id: concurrency
                objectName: "settingsConcurrency"
                Layout.fillWidth: true
                validator: IntValidator { bottom: 1; top: 64 }
            }
        }
    }
}
