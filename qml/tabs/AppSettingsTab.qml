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
    changes: {
        let names = []
        if(themeCombo.currentValue !== settings.activeTheme) names.push(qsTr("Theme"))
        if(serversDir.text !== settings.serversDir) names.push(qsTr("Servers directory"))
        if(clientsDir.text !== settings.clientsDir) names.push(qsTr("Clients directory"))
        if(tray.checked !== settings.minimizeToTray) names.push(qsTr("Close to system tray"))
        if(detach.checked !== settings.detachServersOnClose) names.push(qsTr("Keep servers running"))
        if(startup.checked !== settings.launchOnSystemBoot) names.push(qsTr("Launch at sign-in"))
        if(Number(lines.text) !== settings.consoleLinesBufferLimit) names.push(qsTr("Console history"))
        if(hideWhilePlaying.checked !== settings.hideWhilePlaying) names.push(qsTr("Hide Hopper while playing"))
        if(curseForgeKey.text.trim() !== settings.curseForgeApiKey) names.push(qsTr("CurseForge API key"))
        return names
    }
    valid: serversDir.text.trim().length > 0 && clientsDir.text.trim().length > 0 && lines.acceptableInput && themeCombo.currentIndex >= 0
    validationMessage: qsTr("Choose a theme and directories, and enter a console limit from 10 to 100,000 lines.")

    function restore() {
        themeCombo.currentIndex = themeCombo.find(settings.activeTheme)
        serversDir.text = settings.serversDir
        clientsDir.text = settings.clientsDir
        tray.checked = settings.minimizeToTray
        detach.checked = settings.detachServersOnClose
        hideWhilePlaying.checked = settings.hideWhilePlaying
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
            fail(qsTr("Stop servers and finish or cancel server creation before changing the directory."))
            return
        }
        if(clientsDir.text !== settings.clientsDir && !ClientManager.canChangeClientsDirectory()) {
            fail(qsTr("Close running clients and let downloads finish before changing the directory."))
            return
        }
        const previousTheme = ThemeManager.themeName
        if(!ThemeManager.loadTheme(themeCombo.currentValue)) {
            fail(qsTr("Could not load the selected theme. Choose another theme or fix its file."))
            return
        }
        if(commit(settings, {
            activeTheme: themeCombo.currentValue, serversDir: serversDir.text.trim(),
            clientsDir: clientsDir.text.trim(), hideWhilePlaying: hideWhilePlaying.checked,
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

    FolderDialog {
        id: clientsDirectoryDialog
        title: qsTr("Select clients directory")
        currentFolder: SettingsManager.localFileUrl(clientsDir.text)
        onAccepted: clientsDir.text = SettingsManager.localFilePath(selectedFolder)
    }

    DashboardCard {
        title: qsTr("General")
        iconSource: "../../rsc/icons/window.svg"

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
            label: qsTr("Clients directory")
            tooltip: qsTr("Loads clients from this folder. Existing files are not moved.")
            StyledTextField { id: clientsDir; objectName: "settingsClientsDirectory"; Layout.fillWidth: true }
            StyledButton { text: qsTr("Browse…"); secondary: true; onClicked: clientsDirectoryDialog.open() }
        }
    }

    DashboardCard {
        title: qsTr("Behavior")
        iconSource: "../../rsc/icons/sliders.svg"

        SettingsField {
            label: qsTr("Close to system tray")
            tooltip: qsTr("Keep Hopper open when closing its window. Use the tray menu to quit.")
            StyledCheckBox { id: tray; Accessible.name: qsTr("Close to system tray") }
            HorizontalSpacer {}
        }
        SettingsField {
            label: qsTr("Hide Hopper while playing")
            tooltip: qsTr("Move Hopper to the tray while a client runs, and bring it back after.")
            StyledCheckBox {
                id: hideWhilePlaying
                objectName: "settingsHideWhilePlaying"
                Accessible.name: qsTr("Hide Hopper while playing")
            }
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
    }

    DashboardCard {
        title: qsTr("Console")
        iconSource: "../../rsc/icons/terminal.svg"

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
    }

    DashboardCard {
        title: qsTr("Mods")
        iconSource: "../../rsc/icons/puzzle.svg"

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
}
