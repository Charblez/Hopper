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
    dirty: Number(minimum.text) !== settings.javaXms || Number(maximum.text) !== settings.javaXmx
           || binary.path !== settings.javaBinary || javaArgs.text !== settings.javaArgs
    valid: minimum.acceptableInput && maximum.acceptableInput && Number(maximum.text) >= Number(minimum.text)
    validationMessage: qsTr("Use at least 512 MB. Maximum RAM must be at least the minimum RAM.")
    function restore() {
        minimum.text = settings.javaXms
        maximum.text = settings.javaXmx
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
        if(commit(settings, { javaXms: Number(minimum.text), javaXmx: Number(maximum.text),
            javaBinary: binary.path, javaArgs: javaArgs.text },
            function() { return SettingsManager.saveDefaultsSettings() })) restore()
    }
    SettingsField {
        label: qsTr("Minimum Java RAM (MB)")
        tooltip: qsTr("Memory allocated when a server starts.")
        StyledTextField { id: minimum; objectName: "settingsMinRam"; Layout.fillWidth: true; validator: IntValidator { bottom: 512 } }
    }
    SettingsField {
        label: qsTr("Maximum Java RAM (MB)")
        tooltip: qsTr("Upper memory limit for the Java process.")
        StyledTextField { id: maximum; objectName: "settingsMaxRam"; Layout.fillWidth: true; validator: IntValidator { bottom: 512 } }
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
        label: qsTr("Additional Java arguments")
        tooltip: qsTr("Extra JVM options. Quote arguments containing spaces.")
        StyledTextField { id: javaArgs; Layout.fillWidth: true; placeholderText: "-XX:+UseG1GC" }
    }
}
