//---------------------------------------------------------------------------
// Filename: ConsoleOutputView.qml
// Author: Charles Bassani
// Description: Colorized console output that follows new lines while
//              scrolled to the bottom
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
    required property ConsoleDocument document
    property string searchText: ""
    property bool offline: false
    property bool filterActive: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property bool _following: true
    readonly property Flickable _flickable: outputScroll.contentItem

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal resetFiltersRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function scrollToEnd()
    {
        if(!_flickable) return
        _flickable.contentY = Math.max(0, _flickable.contentHeight - _flickable.height)
        _following = true
    }

    function _isAtBottom()
    {
        return _flickable.contentY >= _flickable.contentHeight - _flickable.height - 16
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.document
        function onTextChanged()
        {
            //Only follow when the reader hasn't scrolled up to look at something
            if(root._flickable) root._following = root._isAtBottom()
            output.text = root.document.text
            if(root._following) Qt.callLater(root.scrollToEnd)
        }
    }

    Connections
    {
        target: root._flickable
        function onContentYChanged()
        {
            if(root._flickable) root._following = root._isAtBottom()
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    color: ThemeManager.surface1
    clip: true

    Component.onCompleted:
    {
        output.text = document.text
        Qt.callLater(scrollToEnd)
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ConsoleSyntaxHighlighter
    {
        textDocument: output.textDocument
        searchText: root.searchText
    }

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

    StyledMenu
    {
        id: outputMenu
        objectName: "consoleOutputMenu"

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
            enabled: root.document.shownLines > 0
            onTriggered:
            {
                if(root.document.copyToClipboard())
                    NotificationManager.show(qsTr("Copied console output."), "good")
            }
        }
    }

    StyledButton /* Floating Jump to Bottom Pill */
    {
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 14
        visible: !root._following && root.document.shownLines > 0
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
        visible: root.document.shownLines === 0

        SvgIcon
        {
            Layout.alignment: Qt.AlignHCenter
            size: 28
            color: ThemeManager.contrastDull
            source: root.document.totalLines > 0 ? "../../rsc/icons/search.svg"
                  : !root.offline ? "../../rsc/icons/window.svg"
                  : "../../rsc/icons/plug.svg"
        }

        StyledText
        {
            Layout.fillWidth: true
            horizontalAlignment: Text.AlignHCenter
            font.pixelSize: 15
            font.weight: Font.DemiBold
            color: ThemeManager.contrast
            text: root.document.totalLines > 0 ? qsTr("No matching lines")
                : !root.offline ? qsTr("Waiting for output…")
                : qsTr("Server offline")
        }

        StyledButton
        {
            Layout.alignment: Qt.AlignHCenter
            Layout.topMargin: 4
            visible: root.document.totalLines > 0 && root.filterActive
            secondary: true
            implicitWidth: Math.max(132, implicitContentWidth + 28)
            iconSize: 14
            iconSource: "../../rsc/icons/undo.svg"
            text: qsTr("Reset filters")
            onClicked: root.resetFiltersRequested()
        }
    }
}
