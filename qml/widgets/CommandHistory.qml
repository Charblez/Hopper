//---------------------------------------------------------------------------
// Filename: CommandHistory.qml
// Author: Charles Bassani
// Description: Sent console commands, stepped through like a shell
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
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int _maxCommands: 100
    property var _commands: []
    property int _index: -1        //-1 while the user's own draft is shown
    property string _draft: ""

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function add(command)
    {
        if(_commands[_commands.length - 1] !== command)
        {
            _commands.push(command)
            if(_commands.length > _maxCommands)
                _commands.splice(0, _commands.length - _maxCommands)
        }
        _index = -1
        _draft = ""
    }

    //step -1 goes to an older command, +1 back toward the draft
    //Returns the text to show, or null when there is nowhere to go
    function recall(step, currentText)
    {
        if(_commands.length === 0 || (_index === -1 && step > 0)) return null

        if(_index === -1)
        {
            _draft = currentText
            _index = _commands.length - 1
        }
        else _index = Math.max(0, _index + step)

        if(_index >= _commands.length)
        {
            _index = -1
            return _draft
        }
        return _commands[_index]
    }
}
