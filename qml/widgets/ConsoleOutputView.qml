//---------------------------------------------------------------------------
// Filename: ConsoleOutputView.qml
// Author: Charles Bassani
// Description: Virtualized colorized console output that follows new lines
//              while scrolled to the bottom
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
    property bool _programmaticScroll: false
    property int _selAnchor: -1
    property int _selEnd: -1
    readonly property bool _hasSelection: _selAnchor >= 0 && _selEnd >= 0
    readonly property int _selMin: _hasSelection ? Math.min(_selAnchor, _selEnd) : -1
    readonly property int _selMax: _hasSelection ? Math.max(_selAnchor, _selEnd) : -1

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal resetFiltersRequested()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function scrollToEnd()
    {
        if(output.count <= 0)
        {
            _following = true
            return
        }
        _programmaticScroll = true
        output.positionViewAtEnd()
        _programmaticScroll = false
        _following = true
    }

    function _isAtBottom()
    {
        if(output.contentHeight <= output.height) return true
        return output.atYEnd || output.contentY >= output.originY + output.contentHeight - output.height - 16
    }

    function _clearSelection()
    {
        _selAnchor = -1
        _selEnd = -1
    }

    function _copySelection()
    {
        if(!_hasSelection) return false
        if(root.document.copyRange(_selMin, _selMax))
        {
            NotificationManager.show(qsTr("Copied selection."), "good")
            return true
        }
        return false
    }

    function _copyAll()
    {
        if(root.document.copyToClipboard())
            NotificationManager.show(qsTr("Copied console output."), "good")
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: root.document
        function onModelReset()
        {
            root._clearSelection()
            if(root._following) Qt.callLater(root.scrollToEnd)
        }
        function onRowsInserted()
        {
            if(root._following) Qt.callLater(root.scrollToEnd)
        }
        function onRowsRemoved()
        {
            if(root._selAnchor >= output.count || root._selEnd >= output.count)
                root._clearSelection()
            if(root._following) Qt.callLater(root.scrollToEnd)
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    color: ThemeManager.surface1
    clip: true

    Component.onCompleted: Qt.callLater(scrollToEnd)

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ListView
    {
        id: output
        objectName: "logTextViewOutput"
        anchors.fill: parent
        anchors.margins: ThemeManager.borderWidthPx
        leftMargin: ThemeManager.contentSpacingPx * 2
        rightMargin: ThemeManager.contentSpacingPx * 2
        topMargin: ThemeManager.contentSpacingPx * 2
        bottomMargin: ThemeManager.contentSpacingPx * 2
        model: root.document
        reuseItems: true
        cacheBuffer: 240
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        ScrollBar.vertical: ScrollBar {}

        onContentYChanged:
        {
            if(!root._programmaticScroll && (moving || dragging || flicking))
                root._following = root._isAtBottom()
        }

        onMovementEnded: root._following = root._isAtBottom()
        onFlickEnded: root._following = root._isAtBottom()

        WheelHandler
        {
            onWheel: Qt.callLater(function() { root._following = root._isAtBottom() })
        }

        Keys.onPressed: (event) =>
        {
            if(event.matches(StandardKey.Copy))
            {
                if(root._hasSelection) root._copySelection()
                else root._copyAll()
                event.accepted = true
            }
            else if(event.matches(StandardKey.SelectAll) && output.count > 0)
            {
                root._selAnchor = 0
                root._selEnd = output.count - 1
                event.accepted = true
            }
        }

        delegate: Rectangle
        {
            id: rowItem
            required property int index
            required property string formattedText
            readonly property bool selected: root._hasSelection
                                             && index >= root._selMin
                                             && index <= root._selMax

            width: output.width - output.leftMargin - output.rightMargin
            height: lineLabel.implicitHeight + 2
            color: selected ? ThemeManager.primaryFill : "transparent"

            Text
            {
                id: lineLabel
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                text: rowItem.formattedText
                textFormat: Text.RichText
                wrapMode: Text.Wrap
                color: ThemeManager.contrast
                font: ThemeManager.consoleFont
            }

            MouseArea
            {
                anchors.fill: parent
                acceptedButtons: Qt.LeftButton | Qt.RightButton
                onClicked: (mouse) =>
                {
                    output.forceActiveFocus()
                    if(mouse.button === Qt.RightButton)
                    {
                        if(!rowItem.selected)
                        {
                            root._selAnchor = rowItem.index
                            root._selEnd = rowItem.index
                        }
                        outputMenu.popup()
                        return
                    }

                    if((mouse.modifiers & Qt.ShiftModifier) && root._selAnchor >= 0)
                    {
                        root._selEnd = rowItem.index
                    }
                    else
                    {
                        root._selAnchor = rowItem.index
                        root._selEnd = rowItem.index
                    }
                }
            }
        }

        TapHandler
        {
            acceptedButtons: Qt.RightButton
            onTapped: outputMenu.popup()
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
            enabled: root._hasSelection
            onTriggered: root._copySelection()
        }

        Action
        {
            text: qsTr("Copy all")
            icon.source: "../../rsc/icons/fileText.svg"
            enabled: root.document.shownLines > 0
            onTriggered: root._copyAll()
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
            font: ThemeManager.subheadingFont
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
