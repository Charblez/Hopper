//---------------------------------------------------------------------------
// Filename: UnsavedEdits.qml
// Author: Charles Bassani
// Description: Everything unsaved on a page, saved or discarded together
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
    //Objects with changes (names of what is edited), valid, problem (why it
    //can't be saved, or why saving failed), save() and revert()
    property var editors: []

    readonly property var changes: editors.reduce((all, editor) => editor ? all.concat(editor.changes) : all, [])
    readonly property bool dirty: changes.length > 0
    readonly property bool valid: editors.every(editor => !editor || editor.changes.length === 0 || editor.valid)
    readonly property string problem:
    {
        for(const editor of editors)
            if(editor && editor.changes.length > 0 && editor.problem.length > 0) return editor.problem
        return ""
    }
    readonly property string summary:
    {
        const shown = changes.slice(0, 4).join(", ")
        return changes.length > 4 ? qsTr("%1 and %2 more").arg(shown).arg(changes.length - 4) : shown
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal saved(var changes)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Whatever fails stays edited, so it can be fixed and saved again
    function save()
    {
        if(!valid) return false

        const saving = changes
        let ok = true
        for(const editor of editors)
            if(editor && editor.changes.length > 0 && !editor.save()) ok = false
        if(ok && saving.length > 0) saved(saving)
        return ok
    }

    function revert()
    {
        for(const editor of editors)
            if(editor && editor.changes.length > 0) editor.revert()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
}
