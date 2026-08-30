//---------------------------------------------------------------------------
// Filename: AppSettingsTab.qml
// Author: Charles Bassani
// Description: Tab for app settings
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    id: root
    anchors.fill: parent
    anchors.margins: ThemeManager.contentSpacingPx
    property AppSettings _settings: SettingsManager.appSettings
    readonly property bool _resettable: serversDirTF.text !== _settings.serversDir
                                        || minimizeToTrayCB.checked !== _settings.minimizeToTray
                                        || detachServersOnCloseCB.checked !== _settings.detachServersOnClose
                                        || launchOnSystemBootCB.checked !== _settings.launchOnSystemBoot
                                        || +consoleLinesBufferLimitTF.text !== _settings.consoleLinesBufferLimit

    function restore()
    {
        serversDirTF.text = _settings.serversDir
        minimizeToTrayCB.checked = _settings.minimizeToTray
        detachServersOnCloseCB.checked = _settings.detachServersOnClose
        launchOnSystemBootCB.checked = _settings.launchOnSystemBoot
        consoleLinesBufferLimitTF.text = _settings.consoleLinesBufferLimit
    }

    function save()
    {
        _settings.serversDir = serversDirTF.text
        _settings.minimizeToTray = minimizeToTrayCB.checked
        _settings.detachServersOnClose = detachServersOnCloseCB.checked
        _settings.launchOnSystemBoot = launchOnSystemBootCB.checked
        _settings.consoleLinesBufferLimit = consoleLinesBufferLimitTF.text
        SettingsManager.saveAppSettings()
    }

    ActiveFocusCatcher {}

    StyledColumnLayout
    {
        anchors.fill: parent

        ScrollView
        {
            id: scrollView
            Layout.fillWidth: true
            Layout.fillHeight: true

            TapHandler
            {
                onTapped: scrollView.forceActiveFocus()
            }

            StyledColumnLayout
            {
                width: scrollView.availableWidth

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "App Theme"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledCombo
                    {
                        id: themeCombo
                        model: ThemeManager.themes
                        Layout.fillWidth: true

                        onCurrentValueChanged: ThemeManager.loadTheme(themeCombo.currentValue)

                        selectedDelegate: StyledText
                        {
                            text: themeCombo.currentValue
                            verticalAlignment: Qt.AlignVCenter
                        }

                        delegate: ItemDelegate
                        {
                            required property string modelData

                            width: ListView.view.width

                            background: null
                            padding: 0
                            topPadding: 0
                            bottomPadding: 0
                            leftPadding: 0
                            rightPadding: 0

                            hoverEnabled: false

                            contentItem: StyledText
                            {
                                text: modelData
                            }
                        }
                    }
                }

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "Servers Directory"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledTextField
                    {
                        id: serversDirTF
                        Layout.fillWidth: true
                        text: _settings.serversDir
                        placeholderText: _settings.serversDir
                        onAccepted:
                        {
                            if(text.length === 0) text = _settings.serversDir
                        }
                    }
                }

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "Minimize to Tray"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledCheckBox
                    {
                        id: minimizeToTrayCB
                        checked: _settings.minimizeToTray
                    }
                }

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "Detach Servers on Close"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledCheckBox
                    {
                        id: detachServersOnCloseCB
                        checked: _settings.detachServersOnClose
                    }
                }

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "Launch on System Boot"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledCheckBox
                    {
                        id: launchOnSystemBootCB
                        checked: _settings.launchOnSystemBoot
                    }
                }

                StyledRowLayout
                {
                    StyledText
                    {
                        text: "Console Lines Buffer Limit"
                        color: ThemeManager.contrastDull
                        Layout.preferredWidth: 240
                    }

                    StyledTextField
                    {
                        id: consoleLinesBufferLimitTF
                        Layout.fillWidth: true
                        text: _settings.consoleLinesBufferLimit
                        placeholderText: _settings.consoleLinesBufferLimit
                        validator: IntValidator
                        {
                            bottom: 10
                            top: 100000
                        }
                    }
                }
            }
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledButton
            {
                text: "Reset"
                enabled: root._resettable
                secondary: true
                onClicked: restore()
            }

            HorizontalSpacer {}

            StyledButton
            {
                text: "Save"
                enabled: root._resettable
                onClicked: save()
            }
        }
    }
}
