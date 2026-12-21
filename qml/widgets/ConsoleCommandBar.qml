//---------------------------------------------------------------------------
// Filename: ConsoleCommandBar.qml
// Author: Charles Bassani
// Description: Console input with history, parameter-aware autofill and
//              inline completion
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property bool running: false
    property bool busy: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int _barHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx
    property bool _applying: false
    property bool _userNavigatedPopup: false

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias suggestions: autofill.suggestions

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal commandSent()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Changes the text without treating it as typing
    function _setText(text)
    {
        _applying = true
        commandField.text = text
        commandField.cursorPosition = commandField.text.length
        _applying = false
    }

    function send()
    {
        const command = commandField.text.trim()
        if(!running || command.length === 0) return

        ServerManager.writeToProcess(server.id, command)
        history.add(command)
        _setText("")
        autofill.clear()
        _userNavigatedPopup = false
        suggestionPopup.close()
        commandSent()
    }

    function updateSuggestions(forceOpen)
    {
        if(_applying) return
        const text = commandField.text
        _userNavigatedPopup = false

        //Require typing first before opening initial autofill (unless explicitly requested with Ctrl+Space)
        if(text.length === 0 && !forceOpen)
        {
            autofill.clear()
            suggestionPopup.close()
            return
        }

        autofill.update(text)

        //The popup may show only its syntax header (no items) while a parameter hint exists
        const hasItems = autofill.items.length > 0 && !autofill.redundant
        if((hasItems || autofill.hasHint) && commandField.activeFocus)
        {
            suggestionPopup.currentIndex = 0
            suggestionPopup.open()
        }
        else
        {
            suggestionPopup.close()
        }
    }

    function applySuggestion(index)
    {
        const completed = autofill.complete(commandField.text, index)
        if(completed === null) return
        _setText(completed)

        //Completing advances into the next parameter slot so its general options appear immediately
        updateSuggestions(false)
    }

    function recall(step)
    {
        const recalled = history.recall(step, commandField.text)
        if(recalled === null) return
        _setText(recalled)
        autofill.ghostSuffix = ""
        autofill.showHintFor(commandField.text)
        suggestionPopup.close()
    }

    function handleKey(event)
    {
        const popupOpen = suggestionPopup.opened && suggestionPopup.items.length > 0
        if(event.key === Qt.Key_Space && (event.modifiers & Qt.ControlModifier))
        {
            updateSuggestions(true)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Tab)
        {
            if(popupOpen) applySuggestion(suggestionPopup.currentIndex)
            else if(autofill.items.length > 0) applySuggestion(0)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Right
                && commandField.cursorPosition === commandField.text.length
                && autofill.ghostSuffix.length > 0
                && autofill.items.length > 0)
        {
            applySuggestion(0)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Down)
        {
            if(popupOpen)
            {
                suggestionPopup.moveSelection(1)
                _userNavigatedPopup = true
            }
            else recall(1)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Up)
        {
            if(popupOpen)
            {
                suggestionPopup.moveSelection(-1)
                _userNavigatedPopup = true
            }
            else recall(-1)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Escape && suggestionPopup.opened)
        {
            suggestionPopup.close()
            _userNavigatedPopup = false
            event.accepted = true
        }
        else if(event.key === Qt.Key_Return || event.key === Qt.Key_Enter)
        {
            if(popupOpen && _userNavigatedPopup)
            {
                applySuggestion(suggestionPopup.currentIndex)
                event.accepted = true
            }
            else
            {
                send()
                event.accepted = true
            }
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: root._barHeight + 4
    radius: ThemeManager.outerRadiusPx
    color: ThemeManager.surface1
    border.color: !root.running ? ThemeManager.surface2
                : commandField.activeFocus ? ThemeManager.primary0
                : commandBarHover.hovered ? ThemeManager.primary0
                : ThemeManager.surface2

    Behavior on border.color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    CommandHistory { id: history }

    CommandAutofill
    {
        id: autofill
        server: root.server
        onSourceChanged: if(commandField.activeFocus && commandField.text.length > 0) root.updateSuggestions(false)
    }

    HoverHandler { id: commandBarHover }

    RowLayout
    {
        anchors.fill: parent
        anchors.leftMargin: 14
        anchors.rightMargin: 6
        spacing: 8

        Item /* Input + Inline Ghost Completion */
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true

            Text /* Inline Ghost Suffix Overlay */
            {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.right: parent.right
                visible: root.running
                         && commandField.activeFocus
                         && commandField.cursorPosition === commandField.text.length
                         && autofill.ghostSuffix.length > 0
                textFormat: Text.RichText
                font: commandField.font
                text: "<span style=\"color:transparent\">"
                      + suggestionPopup.escapeHtml(commandField.text)
                      + "</span><span style=\"color:" + ThemeManager.contrastDull + "\">"
                      + suggestionPopup.escapeHtml(autofill.ghostSuffix)
                      + "</span>"
                opacity: 0.65
            }

            TextField
            {
                id: commandField
                objectName: "consoleCommandField"
                anchors.fill: parent
                enabled: root.running
                leftPadding: 0
                rightPadding: 0
                verticalAlignment: TextInput.AlignVCenter
                //Placeholder text uses the regular UI font; typed commands stay monospace
                font.family: text.length > 0 ? ThemeManager.monoFont : ThemeManager.font
                font.pixelSize: 13
                font.weight: text.length > 0 ? Font.DemiBold : Font.Normal
                color: root.running ? ThemeManager.contrast : ThemeManager.contrastDull
                selectionColor: ThemeManager.primary0
                selectedTextColor: ThemeManager.contrast
                placeholderTextColor: ThemeManager.contrastDull
                placeholderText: root.running
                                 ? qsTr("Enter a command…")
                                 : root.busy ? qsTr("Starting…")
                                 : qsTr("Server offline")
                background: null

                onTextChanged: root.updateSuggestions(false)
                onActiveFocusChanged: if(!activeFocus) suggestionPopup.close()
                Keys.onPressed: (event) => root.handleKey(event)
            }
        }

        Button /* Clear Input */
        {
            visible: root.running && commandField.text.length > 0
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            padding: 0
            focusPolicy: Qt.NoFocus
            background: null

            onClicked:
            {
                commandField.clear()
                commandField.forceActiveFocus()
            }

            contentItem: SvgIcon
            {
                anchors.centerIn: parent
                size: 14
                source: "../../rsc/icons/cross.svg"
                color: parent.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
            }

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Clear input")
            }
        }

        CommandIndexingSpinner
        {
            visible: autofill.generating
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            running: autofill.generating
            minecraftVersion: root.server.versionInfo.version
        }

        StyledButton /* Send */
        {
            objectName: "consoleSendButton"
            implicitHeight: root._barHeight - 8
            implicitWidth: implicitHeight
            radius: implicitHeight / 2
            iconSize: 16
            iconSource: "../../rsc/icons/enter.svg"
            enabled: root.running && commandField.text.trim().length > 0
            onClicked: root.send()

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Send (Enter)")
            }
        }
    }

    ConsoleSuggestionPopup
    {
        id: suggestionPopup
        parent: root
        x: 0
        y: -height - 6
        width: root.width
        items: autofill.redundant ? [] : autofill.items
        headerTitle: autofill.headerTitle(commandField.text)
        paramTokens: autofill.paramHint.tokens || []
        activeTokenIndex: autofill.paramHint.activeIndex ?? -1
        activeDescription: autofill.paramHint.activeDescription || ""
        queryPrefix: autofill.currentPrefix(commandField.text)
        onSuggestionAccepted: (index) => root.applySuggestion(index)
    }
}
