//---------------------------------------------------------------------------
// Filename: DefaultsSettingsTab.qml
// Author: Charles Bassani
// Description: Tab for defaults settings
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts
import QtQuick.Dialogs

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    id: root
    property DefaultsSettings _settings: SettingsManager.defaultsSettings
    readonly property bool _resettable: +javaXmsTF.text !== _settings.javaXms
                                        || +javaXmxTF.text !== _settings.javaXmx
                                        || javaBinaryTF.text !== _settings.javaBinary
                                        || javaArgsTF.text !== _settings.javaArgs
    readonly property bool _saveable: root._minRam >= 512 && root._maxRam > root._minRam
    readonly property int _minRam: parseInt(javaXmsTF.text, 10) || 0
    readonly property int _maxRam: parseInt(javaXmxTF.text, 10) || 0


    function restore()
    {
        javaXmsTF.text = _settings.javaXms
        javaXmxTF.text = _settings.javaXmx
        javaBinaryTF.text = _settings.javaBinary
        javaArgsTF.text = _settings.javaArgs
    }

    function save()
    {
        if(root._saveable)
        {
            _settings.javaXms = root._minRam
            _settings.javaXmx = root._maxRam
            _settings.javaBinary = javaBinaryTF.text
            _settings.javaArgs = javaArgsTF.text
            SettingsManager.saveDefaultsSettings()
        }
    }

    ActiveFocusCatcher {}

    StyledColumnLayout
    {
        anchors.fill: parent

        StyledRowLayout
        {
            StyledText
            {
                text: "Min Java RAM (MB)"
                color: ThemeManager.contrastDull
                Layout.preferredWidth: 240
            }

            StyledTextField
            {
                id: javaXmsTF
                Layout.fillWidth: true
                text: _settings.javaXms
                placeholderText: _settings.javaXms
                validator: IntValidator
                {
                    bottom: 512
                    top: root._maxRam > 512 ? root._maxRam - 1 : 2147483647                }
            }
        }

        StyledRowLayout
        {
            StyledText
            {
                text: "Max Java RAM (MB)"
                color: ThemeManager.contrastDull
                Layout.preferredWidth: 240
            }

            StyledTextField
            {
                id: javaXmxTF
                Layout.fillWidth: true
                text: _settings.javaXmx
                placeholderText: _settings.javaXmx
                validator: IntValidator
                {
                    bottom: Math.max(512, root._minRam + 1)
                }
            }
        }

        StyledRowLayout
        {
            StyledText
            {
                text: "Java Binary"
                color: ThemeManager.contrastDull
                Layout.preferredWidth: 240
            }

            StyledTextField
            {
                id: javaBinaryTF
                Layout.fillWidth: true
                text: _settings.javaBinary
                placeholderText: _settings.javaBinary
            }
        }

        StyledRowLayout
        {
            StyledText
            {
                text: "Java Args"
                color: ThemeManager.contrastDull
                Layout.preferredWidth: 240
            }

            StyledTextField
            {
                id: javaArgsTF
                Layout.fillWidth: true
                text: _settings.javaArgs
                placeholderText: _settings.javaArgs
            }
        }

        VerticalSpacer {}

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

            StyledText
            {
                opacity: root._saveable ? 0.0 : 1.0
                color: ThemeManager.bad
                text: "Max RAM > Min RAM"
            }

            StyledButton
            {
                text: "Save"
                enabled: root._resettable && root._saveable
                onClicked: save()
            }
        }
    }
}
