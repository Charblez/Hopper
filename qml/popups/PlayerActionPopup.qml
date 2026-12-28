//---------------------------------------------------------------------------
// Filename: PlayerActionPopup.qml
// Author: Charles Bassani
// Description: Asks for a reason before a kick or ban, or for the name
//              to put on the whitelist
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property PlayerManager manager

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property string _action: "kick"       //"kick", "ban" or "whitelist"
    property string _key: ""
    property string _name: ""
    readonly property bool _whitelist: _action === "whitelist"

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function askKick(key, name) { _ask("kick", key, name) }
    function askBan(key, name) { _ask("ban", key, name) }
    function askWhitelist() { _ask("whitelist", "", "") }

    function _ask(action, key, name)
    {
        _action = action
        _key = key
        _name = name
        field.text = ""
        open()
    }

    function _title()
    {
        if(_whitelist) return qsTr("Add to whitelist")
        return _action === "ban" ? qsTr("Ban %1?").arg(_name) : qsTr("Kick %1?").arg(_name)
    }

    function _confirm()
    {
        if(!confirmButton.enabled) return
        if(_whitelist) manager.whitelistName(field.text)
        else if(_action === "ban") manager.ban(_key, field.text)
        else manager.kick(_key, field.text)
        close()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "playerActionPopup"
    width: 420
    padding: ThemeManager.contentSpacingPx * 2
    onOpened: field.forceActiveFocus()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledText
        {
            Layout.fillWidth: true
            text: root._title()
            textFormat: Text.PlainText
            font: ThemeManager.headingFont
        }

        StyledTextField
        {
            id: field
            objectName: "playerActionField"
            Layout.fillWidth: true
            maximumLength: root._whitelist ? 33 : 200
            placeholderText: root._whitelist ? qsTr("Player name") : qsTr("Reason (optional)")
            onAccepted: root._confirm()
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledButton
            {
                implicitWidth: 100
                text: qsTr("Cancel")
                secondary: true
                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                id: confirmButton
                objectName: "playerActionConfirm"
                implicitWidth: 100
                enabled: !root._whitelist || field.text.trim().length > 0
                text: root._whitelist ? qsTr("Add") : root._action === "ban" ? qsTr("Ban") : qsTr("Kick")
                backgroundColor: root._whitelist ? ThemeManager.primary0 : ThemeManager.bad
                backgroundColorHovered: root._whitelist ? ThemeManager.primary1 : ThemeManager.danger
                borderColor: backgroundColor
                onClicked: root._confirm()
            }
        }
    }
}
