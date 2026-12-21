//---------------------------------------------------------------------------
// Filename: AppSettingsTab.qml
// Author: Charles Bassani
// Description: Stages and saves the app settings
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Layouts
import QtQuick.Dialogs

SettingsTabFrame {
    id: root
    readonly property AppSettings settings: SettingsManager.appSettings
    dirty: themeCombo.currentValue !== settings.activeTheme
           || serversDir.text !== settings.serversDir
           || tray.checked !== settings.minimizeToTray
           || detach.checked !== settings.detachServersOnClose
           || startup.checked !== settings.launchOnSystemBoot
           || Number(lines.text) !== settings.consoleLinesBufferLimit
           || curseForgeKey.text.trim() !== settings.curseForgeApiKey
    valid: serversDir.text.trim().length > 0 && lines.acceptableInput && themeCombo.currentIndex >= 0
    validationMessage: qsTr("Choose a theme and directory, and enter a console limit from 10 to 100,000 lines.")

    function restore() {
        themeCombo.currentIndex = themeCombo.find(settings.activeTheme)
        serversDir.text = settings.serversDir
        tray.checked = settings.minimizeToTray
        detach.checked = settings.detachServersOnClose
        startup.checked = settings.launchOnSystemBoot
        lines.text = settings.consoleLinesBufferLimit
        curseForgeKey.text = settings.curseForgeApiKey
    }
    Component.onCompleted: restore()
    Connections {
        target: SettingsManager
        function onAppSettingsSaved() { root.restore() }
    }
    onRevertRequested: restore()
    onSaveRequested: {
        if(serversDir.text !== settings.serversDir && !ServerManager.canChangeServersDirectory()) {
            saveFailed = true
            feedback = qsTr("Stop servers and finish or cancel server creation before changing the directory.")
            return
        }
        const previousTheme = ThemeManager.themeName
        if(!ThemeManager.loadTheme(themeCombo.currentValue)) {
            saveFailed = true
            feedback = qsTr("Could not load the selected theme. Choose another theme or fix its file.")
            return
        }
        if(commit(settings, {
            activeTheme: themeCombo.currentValue, serversDir: serversDir.text.trim(),
            minimizeToTray: tray.checked, detachServersOnClose: detach.checked,
            launchOnSystemBoot: startup.checked, consoleLinesBufferLimit: Number(lines.text),
            curseForgeApiKey: curseForgeKey.text.trim()
        }, function() { return SettingsManager.saveAppSettings() })) restore()
        else ThemeManager.loadTheme(previousTheme)
    }

    FolderDialog {
        id: directoryDialog
        title: qsTr("Select servers directory")
        currentFolder: SettingsManager.localFileUrl(serversDir.text)
        onAccepted: serversDir.text = SettingsManager.localFilePath(selectedFolder)
    }
    SettingsField {
        label: qsTr("App theme")
        tooltip: qsTr("Applied when you save.")
        StyledCombo {
            id: themeCombo
            objectName: "settingsTheme"
            Layout.fillWidth: true
            model: ThemeManager.themes
            selectedDelegate: StyledText { text: themeCombo.currentText; verticalAlignment: Text.AlignVCenter }
            delegate: StyledComboItem {
                required property string modelData
                required property int index
                text: modelData
                selected: themeCombo.currentIndex === index
            }
        }
    }
    SettingsField {
        label: qsTr("Servers directory")
        tooltip: qsTr("Loads servers from this folder. Existing files are not moved.")
        StyledTextField { id: serversDir; objectName: "settingsServersDirectory"; Layout.fillWidth: true }
        StyledButton { text: qsTr("Browse…"); secondary: true; onClicked: directoryDialog.open() }
    }
    SettingsField {
        label: qsTr("Close to system tray")
        tooltip: qsTr("Keep Hopper open when closing its window. Use the tray menu to quit.")
        StyledCheckBox { id: tray; Accessible.name: qsTr("Close to system tray") }
        HorizontalSpacer {}
    }
    SettingsField {
        label: qsTr("Keep servers running on quit")
        tooltip: qsTr("Detached servers continue independently. Hopper cannot reconnect to their console or stop them after reopening.")
        StyledCheckBox { id: detach; Accessible.name: qsTr("Keep servers running on quit") }
        HorizontalSpacer {}
    }
    SettingsField {
        label: qsTr("Launch at sign-in")
        tooltip: SettingsManager.startupSupported ? qsTr("Start Hopper when you sign in to Windows.") : qsTr("Available on Windows.")
        StyledCheckBox { id: startup; enabled: SettingsManager.startupSupported; Accessible.name: qsTr("Launch at sign-in") }
        HorizontalSpacer {}
    }
    SettingsField {
        label: qsTr("Console history")
        tooltip: qsTr("Retained lines per server, from 10 to 100,000. Lowering this removes older output immediately.")
        StyledTextField {
            id: lines
            objectName: "settingsConsoleLimit"
            Layout.fillWidth: true
            validator: IntValidator { bottom: 10; top: 100000 }
        }
    }
    SettingsField {
        label: qsTr("CurseForge API key")
        tooltip: qsTr("From console.curseforge.com")
        StyledTextField {
            id: curseForgeKey
            objectName: "settingsCurseForgeKey"
            Layout.fillWidth: true
            echoMode: TextInput.Password
            placeholderText: qsTr("Optional")
        }
    }
}
