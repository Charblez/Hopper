//---------------------------------------------------------------------------
// Filename: UnsavedChangesPopup.qml
// Author: Charles Bassani
// Description: Asks what to do with unsaved edits before leaving them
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
    // Internal Properties
    //-----------------------------------------------------------------------
    property UnsavedEdits _edits: null
    property var _proceed: null
    property string _summary: ""

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Runs proceed now when nothing is unsaved, otherwise once the user agrees.
    //Returns whether it ran.
    function guard(edits, proceed)
    {
        if(!edits || !edits.dirty)
        {
            proceed()
            return true
        }

        _edits = edits
        _proceed = proceed
        _summary = edits.summary
        open()
        return false
    }

    function _leave()
    {
        const proceed = _proceed
        close()
        if(proceed) proceed()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "unsavedChangesPopup"
    width: 420
    padding: ThemeManager.contentSpacingPx * 2
    onClosed:
    {
        _edits = null
        _proceed = null
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledText
        {
            text: qsTr("Save your changes?")
            font: ThemeManager.headingFont
        }

        StyledText
        {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            textFormat: Text.PlainText
            color: ThemeManager.contrastDull
            text: qsTr("Unsaved: %1").arg(root._summary)
        }

        StyledRowLayout
        {
            Layout.fillWidth: true

            StyledButton
            {
                objectName: "unsavedCancelButton"
                implicitWidth: 100
                text: qsTr("Cancel")
                secondary: true
                onClicked: root.close()
            }

            HorizontalSpacer {}

            StyledButton
            {
                objectName: "unsavedDiscardButton"
                implicitWidth: 100
                text: qsTr("Discard")
                secondary: true
                onClicked:
                {
                    if(root._edits) root._edits.revert()
                    root._leave()
                }
            }

            StyledButton /* A failed save stays on the page, which says why */
            {
                objectName: "unsavedSaveButton"
                implicitWidth: 100
                text: qsTr("Save")
                onClicked: root._edits && root._edits.save() ? root._leave() : root.close()
            }
        }
    }
}
