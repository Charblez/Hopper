//---------------------------------------------------------------------------
// Filename: ServerConsoleTab.qml
// Author: Charles Bassani
// Description: Live server output and a command line with suggestions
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
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _running: server.status === Server.RUNNING
    property var _history: []
    property int _historyIndex: -1
    property string _draft: ""
    property var _suggestions: []
    property bool _applying: false

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function refresh()
    {
        output.text = ServerManager.consoleText(server.id)
    }

    function send()
    {
        const command = commandField.text.trim()
        if(!_running || command.length === 0) return

        ServerManager.writeToProcess(server.id, command)
        if(_history[_history.length - 1] !== command) _history.push(command)
        _historyIndex = -1
        _draft = ""
        commandField.text = ""
        suggestionPopup.close()
    }

    function updateSuggestions()
    {
        if(_applying) return
        _suggestions = commandField.text.length > 0 ? completer.suggestions(commandField.text) : []
        suggestionList.currentIndex = 0

        //Hide when the only suggestion is what's already typed
        const word = commandField.text.split(" ").pop().replace(/^\//, "")
        const redundant = _suggestions.length === 1 && _suggestions[0] === word
        if(_suggestions.length > 0 && !redundant && commandField.editing) suggestionPopup.open()
        else suggestionPopup.close()
    }

    function applySuggestion(index)
    {
        const suggestion = _suggestions[index]
        if(suggestion === undefined) return

        //Completing moves to the next word, so offer what can follow it
        commandField.text = completer.complete(commandField.text, suggestion)
        commandField.cursorPosition = commandField.text.length
        updateSuggestions()
    }

    //step -1 goes to an older command, +1 back toward the draft
    function recall(step)
    {
        if(_history.length === 0 || (_historyIndex === -1 && step > 0)) return

        if(_historyIndex === -1)
        {
            _draft = commandField.text
            _historyIndex = _history.length - 1
        }
        else _historyIndex = Math.max(0, _historyIndex + step)

        _applying = true
        if(_historyIndex >= _history.length)
        {
            _historyIndex = -1
            commandField.text = _draft
        }
        else commandField.text = _history[_historyIndex]
        commandField.cursorPosition = commandField.text.length
        _applying = false
        suggestionPopup.close()
    }

    function handleKey(event)
    {
        const popupOpen = suggestionPopup.opened
        if(event.key === Qt.Key_Tab)
        {
            if(popupOpen) applySuggestion(suggestionList.currentIndex)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Down)
        {
            if(popupOpen) suggestionList.incrementCurrentIndex()
            else recall(1)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Up)
        {
            if(popupOpen) suggestionList.decrementCurrentIndex()
            else recall(-1)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Escape && popupOpen)
        {
            suggestionPopup.close()
            event.accepted = true
        }
        else if((event.key === Qt.Key_Return || event.key === Qt.Key_Enter) && popupOpen)
        {
            applySuggestion(suggestionList.currentIndex)
            event.accepted = true
        }
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: ServerManager
        function onConsoleChanged(id) { if(id === root.server.id) root.refresh() }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverConsoleTab"
    Component.onCompleted: refresh()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ConsoleCompleter
    {
        id: completer
        server: root.server
    }


    LogTextView
    {
        id: output
        Layout.fillWidth: true
        Layout.fillHeight: true
        placeholderText: root._running ? qsTr("Waiting for output…")
                                       : qsTr("Start the server to see its output here.")
    }

    StyledRowLayout /* Command Line */
    {
        id: commandRow
        Layout.fillWidth: true

        StyledTextField
        {
            id: commandField
            objectName: "consoleCommandField"
            Layout.fillWidth: true
            enabled: root._running
            font.family: ThemeManager.monoFont
            placeholderText: root._running ? qsTr("Type a command, such as say Hello")
                                           : qsTr("Start the server to send commands")
            onTextChanged: root.updateSuggestions()
            onEditingChanged: if(!editing) suggestionPopup.close()
            onKeyPressed: (event) => root.handleKey(event)
            onAccepted: root.send()
        }

        StyledButton
        {
            text: qsTr("Send")
            enabled: root._running && commandField.text.trim().length > 0
            onClicked: root.send()
        }
    }

    Popup /* Suggestions */
    {
        id: suggestionPopup
        objectName: "consoleSuggestions"
        parent: commandRow
        x: 0
        y: -height - 4
        width: commandField.width
        height: Math.min(suggestionList.contentHeight, ThemeManager.fieldHeightPx * 8) + padding * 2
        padding: 4
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
        focus: false

        background: ContainerRect
        {
            color: ThemeManager.surface2
            border.color: ThemeManager.surface3
            radius: ThemeManager.innerRadiusPx
        }

        contentItem: ListView
        {
            id: suggestionList
            clip: true
            model: root._suggestions
            boundsBehavior: Flickable.StopAtBounds
            highlightMoveDuration: 0

            delegate: StyledComboItem
            {
                required property string modelData
                required property int index
                text: modelData
                selected: suggestionList.currentIndex === index
                detail: index === suggestionList.currentIndex ? qsTr("Tab") : ""

                //Keep typing focus in the command field
                focusPolicy: Qt.NoFocus
                onClicked: root.applySuggestion(index)
            }
        }
    }
}
