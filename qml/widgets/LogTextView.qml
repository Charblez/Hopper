//---------------------------------------------------------------------------
// Filename: LogTextView.qml
// Author: Charles Bassani
// Description: Read-only monospace output that keeps following new lines
//              while scrolled to the bottom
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
ContainerRect
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string text
    property string placeholderText

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _following: true
    readonly property Flickable _flickable: scrollView.contentItem

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function scrollToEnd()
    {
        _flickable.contentY = Math.max(0, _flickable.contentHeight - _flickable.height)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    color: ThemeManager.surface1
    clip: true

    //Only follow when the reader hasn't scrolled up to look at something
    onTextChanged:
    {
        _following = _flickable.contentY >= _flickable.contentHeight - _flickable.height - 8
        output.text = text
        if(_following) Qt.callLater(scrollToEnd)
    }

    Component.onCompleted:
    {
        output.text = text
        Qt.callLater(scrollToEnd)
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ScrollView
    {
        id: scrollView
        anchors.fill: parent
        anchors.margins: ThemeManager.borderWidthPx

        TextArea
        {
            id: output
            objectName: "logTextViewOutput"
            readOnly: true
            selectByMouse: true
            textFormat: TextEdit.PlainText
            wrapMode: TextEdit.Wrap
            color: ThemeManager.contrast
            selectionColor: ThemeManager.primary0
            selectedTextColor: ThemeManager.contrast
            font.family: ThemeManager.monoFont
            font.pixelSize: 12
            padding: ThemeManager.contentSpacingPx * 2
            background: null
        }
    }

    StyledText /* Empty State */
    {
        anchors.centerIn: parent
        width: parent.width - ThemeManager.contentSpacingPx * 4
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.WordWrap
        visible: root.text.length === 0
        color: ThemeManager.contrastDull
        text: root.placeholderText
    }
}
