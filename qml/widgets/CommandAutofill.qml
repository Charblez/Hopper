//---------------------------------------------------------------------------
// Filename: CommandAutofill.qml
// Author: Charles Bassani
// Description: Suggestions, parameter hint and inline completion for the
//              command being typed
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
QtObject
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property var suggestions: []         //Plain texts of items
    property var items: []
    property var paramHint: ({})
    property string ghostSuffix: ""
    property bool redundant: false       //The only suggestion is already typed

    readonly property bool hasHint: Boolean(paramHint && paramHint.tokens && paramHint.tokens.length > 0)

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias generating: completer.generating

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    //Players or command data changed, so the suggestions may be outdated
    signal sourceChanged()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function currentPrefix(text)
    {
        if(!text || text.length === 0 || text.endsWith(" ")) return ""
        const parts = text.split(" ")
        return parts[parts.length - 1].replace(/^\//, "")
    }

    function clear()
    {
        items = []
        suggestions = []
        paramHint = ({})
        ghostSuffix = ""
    }

    function update(text)
    {
        const rich = completer.suggestItems(text)
        items = rich
        suggestions = rich.map(item => item.text)
        showHintFor(text)

        const topText = rich.length > 0 ? rich[0].text : ""
        ghostSuffix = completer.ghostSuffix(text, topText)

        //Redundant only when the sole suggestion is typed verbatim without a trailing space
        redundant = !text.endsWith(" ") && rich.length === 1
                    && rich[0].text.toLowerCase() === currentPrefix(text).toLowerCase()
    }

    function showHintFor(text)
    {
        paramHint = text.length > 0 ? completer.parameterHint(text) : ({})
    }

    //Returns text with the item at index filled in, or null without such an item
    function complete(text, index)
    {
        const item = items[index]
        if(!item) return null

        const insert = item.insertText !== undefined ? item.insertText : item.text
        const appendSpace = item.appendSpace !== undefined ? item.appendSpace : true
        return completer.complete(text, insert, appendSpace)
    }

    function headerTitle(text)
    {
        if(text.length === 0) return qsTr("Commands")
        if(paramHint && paramHint.activeName && paramHint.activeName.length > 0)
        {
            const desc = paramHint.activeDescription || ""
            return desc.length > 0 ? (paramHint.activeName + "  ·  " + desc) : paramHint.activeName
        }
        return qsTr("Commands")
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    readonly property ConsoleCompleter _completer: ConsoleCompleter
    {
        id: completer
        server: root.server
        onOnlinePlayersChanged: root.sourceChanged()
        onOfflinePlayersChanged: root.sourceChanged()
        onStateChanged: root.sourceChanged()
    }
}
