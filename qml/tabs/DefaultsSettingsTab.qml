//---------------------------------------------------------------------------
// Filename: DefaultsSettingsTab.qml
// Author: Charles Bassani
// Description: Stages and saves the defaults for new servers
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Layouts

SettingsTabFrame {
    id: root
    readonly property DefaultsSettings settings: SettingsManager.defaultsSettings
    changes: {
        let names = []
        if(Number(memory.minimumText) !== settings.javaXms || Number(memory.maximumText) !== settings.javaXmx)
            names.push(qsTr("Memory"))
        if(binary.path !== settings.javaBinary) names.push(qsTr("Java runtime"))
        if(javaArgs.text !== settings.javaArgs) names.push(qsTr("JVM arguments"))
        return names
    }
    valid: memory.valid
    validationMessage: memory.problem
    function restore() {
        memory.setRange(settings.javaXms, settings.javaXmx)
        binary.path = settings.javaBinary
        javaArgs.text = settings.javaArgs
    }
    Component.onCompleted: restore()
    Connections {
        target: SettingsManager
        function onDefaultsSettingsSaved() { root.restore() }
    }
    onRevertRequested: restore()
    onSaveRequested: {
        if(commit(settings, { javaXms: Number(memory.minimumText), javaXmx: Number(memory.maximumText),
            javaBinary: binary.path, javaArgs: javaArgs.text },
            function() { return SettingsManager.saveDefaultsSettings() })) restore()
    }

    DashboardCard {
        title: qsTr("Java for new servers")
        iconSource: "../../rsc/icons/cpu.svg"

        MemoryRangeEditor {
            id: memory
            namePrefix: "settings"
            smallestMb: 512
            Layout.fillWidth: true
        }
        SettingsField {
            label: qsTr("Java runtime")
            tooltip: qsTr("Used for new servers. The system default follows java on your PATH.")
            JavaRuntimePicker { id: binary; objectName: "settingsJavaRuntime"; Layout.fillWidth: true }
            StyledButton {
                Layout.alignment: Qt.AlignTop
                text: JavaRuntimeManager.scanning ? qsTr("Scanning…") : qsTr("Rescan")
                secondary: true
                enabled: !JavaRuntimeManager.scanning
                onClicked: JavaRuntimeManager.rescan()
            }
        }
        SettingsField {
            label: qsTr("JVM arguments")
            tooltip: qsTr("Extra JVM options. Quote arguments containing spaces.")
            StyledTextField { id: javaArgs; Layout.fillWidth: true; placeholderText: "-XX:+UseG1GC" }
        }
    }
}
