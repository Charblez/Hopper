//---------------------------------------------------------------------------
// Filename: ServerConsoleTab.qml
// Author: Charles Bassani
// Description: Live colorized server console with filtering and smart
//              parameter-aware command autofill
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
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
    readonly property bool _busy: server.status === Server.STARTING || server.status === Server.STOPPING
    readonly property bool _canStart: server.status === Server.STOPPED || server.status === Server.CRASHED
    readonly property int _barHeight: ThemeManager.fieldHeightPx + ThemeManager.contentSpacingPx

    property var _history: []
    property int _historyIndex: -1
    property string _draft: ""
    property var _suggestions: []
    property var _richSuggestions: []
    property var _paramHint: ({})
    property string _ghostSuffix: ""
    property bool _applying: false
    property bool _userNavigatedPopup: false
    property bool _suggestionsRedundant: false

    property alias _showInfo: filterButton.showInfo
    property alias _showWarn: filterButton.showWarn
    property alias _showError: filterButton.showError
    property bool _following: true

    readonly property Flickable _flickable: outputScroll.contentItem
    readonly property bool _hasActiveFilter: searchField.text.length > 0 || !_showInfo || !_showWarn || !_showError

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function updateLevels()
    {
        consoleDoc.levels = (_showInfo ? ConsoleDocument.LEVEL_INFO : 0)
                            | (_showWarn ? ConsoleDocument.LEVEL_WARN : 0)
                            | (_showError ? ConsoleDocument.LEVEL_ERROR : 0)
    }

    function resetFilters()
    {
        searchField.text = ""
        _showInfo = true
        _showWarn = true
        _showError = true
        updateLevels()
    }

    function scrollToEnd()
    {
        if(!_flickable) return
        _flickable.contentY = Math.max(0, _flickable.contentHeight - _flickable.height)
        _following = true
    }

    function _currentPrefix(text)
    {
        if(!text || text.length === 0 || text.endsWith(" ")) return ""
        const parts = text.split(" ")
        return parts[parts.length - 1].replace(/^\//, "")
    }

    function send()
    {
        const command = commandField.text.trim()
        if(!_running || command.length === 0) return

        ServerManager.writeToProcess(server.id, command)
        if(_history[_history.length - 1] !== command) _history.push(command)
        _historyIndex = -1
        _draft = ""
        _applying = true
        commandField.text = ""
        _applying = false
        _richSuggestions = []
        _suggestions = []
        _paramHint = ({})
        _ghostSuffix = ""
        _userNavigatedPopup = false
        suggestionPopup.close()
        scrollToEnd()
    }

    function updateSuggestions(forceOpen)
    {
        if(_applying) return
        const text = commandField.text
        _userNavigatedPopup = false

        //Require typing first before opening initial autofill (unless explicitly requested with Ctrl+Space)
        if(text.length === 0 && !forceOpen)
        {
            _richSuggestions = []
            _suggestions = []
            _paramHint = ({})
            _ghostSuffix = ""
            suggestionPopup.close()
            return
        }

        const rich = completer.suggestItems(text)
        _richSuggestions = rich
        _suggestions = rich.map(item => item.text)
        _paramHint = text.length > 0 ? completer.parameterHint(text) : ({})

        const prefix = _currentPrefix(text)
        const topText = rich.length > 0 ? rich[0].text : ""
        _ghostSuffix = completer.ghostSuffix(text, topText)

        //Hide only when the sole suggestion is already typed verbatim without a trailing space
        const redundant = !text.endsWith(" ") && rich.length === 1
                          && rich[0].text.toLowerCase() === prefix.toLowerCase()
        const hasHint = Boolean(_paramHint && _paramHint.tokens && _paramHint.tokens.length > 0)
        _suggestionsRedundant = redundant

        //The popup may show only its syntax header (no items) while a parameter hint exists
        if(((rich.length > 0 && !redundant) || hasHint) && commandField.activeFocus)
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
        const item = _richSuggestions[index]
        if(!item) return

        const insert = item.insertText !== undefined ? item.insertText : item.text
        const appendSpace = item.appendSpace !== undefined ? item.appendSpace : true
        _applying = true
        commandField.text = completer.complete(commandField.text, insert, appendSpace)
        commandField.cursorPosition = commandField.text.length
        _applying = false

        //Completing advances into the next parameter slot so its general options appear immediately
        updateSuggestions(false)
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
        _ghostSuffix = ""
        _paramHint = commandField.text.length > 0 ? completer.parameterHint(commandField.text) : ({})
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
            else if(_richSuggestions.length > 0) applySuggestion(0)
            event.accepted = true
        }
        else if(event.key === Qt.Key_Right
                && commandField.cursorPosition === commandField.text.length
                && _ghostSuffix.length > 0
                && _richSuggestions.length > 0)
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

    function _popupHeaderTitle()
    {
        if(commandField.text.length === 0) return qsTr("Commands")
        if(_paramHint && _paramHint.activeName && _paramHint.activeName.length > 0)
        {
            const desc = _paramHint.activeDescription || ""
            return desc.length > 0 ? (_paramHint.activeName + "  ·  " + desc) : _paramHint.activeName
        }
        return qsTr("Commands")
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "serverConsoleTab"
    spacing: ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Models & Helpers
    //-----------------------------------------------------------------------
    ConsoleCompleter
    {
        id: completer
        server: root.server
        onOnlinePlayersChanged: if(commandField.activeFocus && commandField.text.length > 0) root.updateSuggestions(false)
        onOfflinePlayersChanged: if(commandField.activeFocus && commandField.text.length > 0) root.updateSuggestions(false)
        onStateChanged: if(commandField.activeFocus && commandField.text.length > 0) root.updateSuggestions(false)
    }

    ConsoleDocument
    {
        id: consoleDoc
        server: root.server
        searchText: searchField.text
        onTextChanged:
        {
            if(root._flickable)
                root._following = root._flickable.contentY >= root._flickable.contentHeight - root._flickable.height - 16
            output.text = text
            if(root._following) Qt.callLater(root.scrollToEnd)
        }
    }

    ConsoleSyntaxHighlighter
    {
        textDocument: output.textDocument
        searchText: searchField.text
    }

    //-----------------------------------------------------------------------
    // Top Console Utility Toolbar
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledTextField
        {
            id: searchField
            objectName: "consoleSearchField"
            Layout.fillWidth: true
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            backgroundColor: ThemeManager.surface1
            borderColor: ThemeManager.surface2
            iconSourceEmpty: "../../rsc/icons/search.svg"
            placeholderText: qsTr("Search")
        }

        StyledText
        {
            visible: searchField.text.length > 0
            font.pixelSize: 12
            color: ThemeManager.contrastDull
            text: qsTr("%1 matches").arg(consoleDoc.matchCount)
        }

        LevelFilterButton /* Level Filter Button */
        {
            id: filterButton
            objectName: "consoleFilterButton"
            namePrefix: "console"
            implicitHeight: root._barHeight
            radius: ThemeManager.outerRadiusPx
            warnCount: consoleDoc.warnCount
            errorCount: consoleDoc.errorCount
            onLevelsToggled: root.updateLevels()
        }
    }

    //-----------------------------------------------------------------------
    // Live Colorized Console Output Viewport
    //-----------------------------------------------------------------------
    ContainerRect
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: ThemeManager.surface1
        clip: true

        ScrollView
        {
            id: outputScroll
            anchors.fill: parent
            anchors.margins: ThemeManager.borderWidthPx

            TextArea
            {
                id: output
                objectName: "logTextViewOutput"
                readOnly: true
                selectByMouse: true
                persistentSelection: true
                textFormat: TextEdit.PlainText
                wrapMode: TextEdit.Wrap
                color: ThemeManager.contrast
                selectionColor: ThemeManager.primary0
                selectedTextColor: ThemeManager.contrast
                font.family: ThemeManager.monoFont
                font.pixelSize: 12
                padding: ThemeManager.contentSpacingPx * 2
                background: null

                TapHandler
                {
                    acceptedButtons: Qt.RightButton
                    onTapped: outputMenu.popup()
                }
            }
        }

        Menu /* Output Context Menu */
        {
            id: outputMenu
            objectName: "consoleOutputMenu"
            padding: 4

            background: ContainerRect
            {
                implicitWidth: 180
                color: ThemeManager.surface2
                border.color: ThemeManager.surface3
                radius: ThemeManager.innerRadiusPx
            }

            delegate: MenuItem
            {
                id: menuItem
                implicitHeight: 30
                leftPadding: 10
                rightPadding: 10
                indicator: null
                arrow: null

                background: Rectangle
                {
                    radius: ThemeManager.innerRadiusPx
                    color: menuItem.highlighted && menuItem.enabled ? ThemeManager.surface1 : "transparent"
                }

                contentItem: RowLayout
                {
                    spacing: 8

                    SvgIcon
                    {
                        Layout.alignment: Qt.AlignVCenter
                        size: 14
                        source: menuItem.icon.source.toString()
                        color: menuItem.enabled ? ThemeManager.contrast : ThemeManager.contrastDull
                    }

                    StyledText
                    {
                        Layout.fillWidth: true
                        Layout.alignment: Qt.AlignVCenter
                        text: menuItem.text
                        font.pixelSize: 12
                        color: menuItem.enabled ? ThemeManager.contrast : ThemeManager.contrastDull
                    }
                }
            }

            Action
            {
                text: qsTr("Copy selection")
                icon.source: "../../rsc/icons/copy.svg"
                enabled: output.selectedText.length > 0
                onTriggered: output.copy()
            }

            Action
            {
                text: qsTr("Copy all")
                icon.source: "../../rsc/icons/fileText.svg"
                enabled: consoleDoc.shownLines > 0
                onTriggered:
                {
                    if(consoleDoc.copyToClipboard())
                        NotificationManager.show(qsTr("Copied console output."), "good")
                }
            }
        }

        Connections
        {
            target: root._flickable
            function onContentYChanged()
            {
                if(!root._flickable) return
                const atBottom = root._flickable.contentY >= root._flickable.contentHeight - root._flickable.height - 16
                if(root._following !== atBottom) root._following = atBottom
            }
        }

        StyledButton /* Floating Jump to Bottom Pill */
        {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 14
            visible: !root._following && consoleDoc.shownLines > 0
            implicitHeight: 32
            implicitWidth: 32
            radius: 16
            secondary: true
            backgroundColor: ThemeManager.surface2
            backgroundColorHovered: ThemeManager.surface3
            borderColor: ThemeManager.primary0
            iconSize: 14
            iconSource: "../../rsc/icons/downArrow.svg"
            onClicked: root.scrollToEnd()

            StyledToolTip
            {
                visible: parent.hovered
                text: qsTr("Jump to bottom")
            }
        }

        ColumnLayout /* Empty & Filtered States */
        {
            anchors.centerIn: parent
            width: Math.min(parent.width - 48, 420)
            spacing: ThemeManager.contentSpacingPx
            visible: consoleDoc.shownLines === 0

            SvgIcon
            {
                Layout.alignment: Qt.AlignHCenter
                size: 28
                color: ThemeManager.contrastDull
                source: consoleDoc.totalLines > 0 ? "../../rsc/icons/search.svg"
                      : root._running || root._busy ? "../../rsc/icons/window.svg"
                      : "../../rsc/icons/plug.svg"
            }

            StyledText
            {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignHCenter
                font.pixelSize: 15
                font.weight: Font.DemiBold
                color: ThemeManager.contrast
                text: consoleDoc.totalLines > 0 ? qsTr("No matching lines")
                    : root._running || root._busy ? qsTr("Waiting for output…")
                    : qsTr("Server offline")
            }

            StyledButton
            {
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 4
                visible: consoleDoc.totalLines > 0 && root._hasActiveFilter
                secondary: true
                implicitWidth: Math.max(132, implicitContentWidth + 28)
                iconSize: 14
                iconSource: "../../rsc/icons/undo.svg"
                text: qsTr("Reset filters")
                onClicked: root.resetFilters()
            }
        }
    }

    //-----------------------------------------------------------------------
    // Smart Command Input Bar
    //-----------------------------------------------------------------------
    ContainerRect
    {
        id: commandBar
        Layout.fillWidth: true
        implicitHeight: root._barHeight + 4
        radius: ThemeManager.outerRadiusPx
        color: ThemeManager.surface1
        border.color: !root._running ? ThemeManager.surface2
                    : commandField.activeFocus ? ThemeManager.primary0
                    : commandBarHover.hovered ? ThemeManager.primary0
                    : ThemeManager.surface2

        Behavior on border.color { StyledColorAnimation {} }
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
                    visible: root._running
                             && commandField.activeFocus
                             && commandField.cursorPosition === commandField.text.length
                             && root._ghostSuffix.length > 0
                    textFormat: Text.RichText
                    font: commandField.font
                    text: "<span style=\"color:transparent\">"
                          + suggestionPopup._escapeHtml(commandField.text)
                          + "</span><span style=\"color:" + ThemeManager.contrastDull + "\">"
                          + suggestionPopup._escapeHtml(root._ghostSuffix)
                          + "</span>"
                    opacity: 0.65
                }

                TextField
                {
                    id: commandField
                    objectName: "consoleCommandField"
                    anchors.fill: parent
                    enabled: root._running
                    leftPadding: 0
                    rightPadding: 0
                    verticalAlignment: TextInput.AlignVCenter
                    //Placeholder text uses the regular UI font; typed commands stay monospace
                    font.family: text.length > 0 ? ThemeManager.monoFont : ThemeManager.font
                    font.pixelSize: 13
                    font.weight: text.length > 0 ? Font.DemiBold : Font.Normal
                    color: root._running ? ThemeManager.contrast : ThemeManager.contrastDull
                    selectionColor: ThemeManager.primary0
                    selectedTextColor: ThemeManager.contrast
                    placeholderTextColor: ThemeManager.contrastDull
                    placeholderText: root._running
                                     ? qsTr("Enter a command…")
                                     : root._busy ? qsTr("Starting…")
                                     : qsTr("Server offline")
                    background: null

                    onTextChanged: root.updateSuggestions(false)
                    onActiveFocusChanged: if(!activeFocus) suggestionPopup.close()
                    Keys.onPressed: (event) => root.handleKey(event)
                }
            }

            Button /* Clear Input */
            {
                visible: root._running && commandField.text.length > 0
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

            Item /* Command Indexing Spinner */
            {
                visible: completer.generating
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28

                Item
                {
                    anchors.centerIn: parent
                    width: 14
                    height: 14

                    SvgIcon
                    {
                        anchors.centerIn: parent
                        size: 14
                        source: "../../rsc/icons/refresh.svg"
                        color: ThemeManager.contrastDull
                    }

                    RotationAnimation on rotation
                    {
                        running: completer.generating
                        from: 0
                        to: 360
                        duration: 1100
                        loops: Animation.Infinite
                    }
                }

                HoverHandler { id: indexingSpinnerHover }

                StyledToolTip
                {
                    visible: indexingSpinnerHover.hovered
                    text: qsTr("Indexing Minecraft %1 commands").arg(root.server.versionInfo.version)
                }
            }

            StyledButton /* Send */
            {
                objectName: "consoleSendButton"
                implicitHeight: root._barHeight - 8
                implicitWidth: implicitHeight
                radius: implicitHeight / 2
                iconSize: 16
                iconSource: "../../rsc/icons/enter.svg"
                enabled: root._running && commandField.text.trim().length > 0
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
            parent: commandBar
            x: 0
            y: -height - 6
            width: commandBar.width
            items: root._suggestionsRedundant ? [] : root._richSuggestions
            headerTitle: root._popupHeaderTitle()
            paramTokens: root._paramHint.tokens || []
            activeTokenIndex: root._paramHint.activeIndex ?? -1
            activeDescription: root._paramHint.activeDescription || ""
            queryPrefix: root._currentPrefix(commandField.text)
            onSuggestionAccepted: (index) => root.applySuggestion(index)
        }
    }

    Component.onCompleted:
    {
        output.text = consoleDoc.text
        Qt.callLater(scrollToEnd)
    }
}
