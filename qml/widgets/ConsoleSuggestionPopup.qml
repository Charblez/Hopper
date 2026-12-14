//---------------------------------------------------------------------------
// Filename: ConsoleSuggestionPopup.qml
// Author: Charles Bassani
// Description: Categorized smart parameter & command autofill popover for
//              the live server console
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Popup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property var items: []
    property string headerTitle: ""
    property string queryPrefix: ""
    property var paramTokens: []
    property int activeTokenIndex: -1
    property string activeDescription: ""
    property alias currentIndex: suggestionList.currentIndex

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal suggestionAccepted(int index)

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function moveSelection(delta)
    {
        if(!items || items.length === 0) return
        const next = (suggestionList.currentIndex + delta + items.length) % items.length
        suggestionList.currentIndex = next
        suggestionList.positionViewAtIndex(next, ListView.Contain)
    }

    function _escapeHtml(str)
    {
        return String(str || "")
            .replace(/&/g, "&amp;")
            .replace(/</g, "&lt;")
            .replace(/>/g, "&gt;")
    }

    function _highlightedText(candidate)
    {
        const text = String(candidate || "")
        const prefix = String(queryPrefix || "")
        if(prefix.length === 0) return _escapeHtml(text)

        const idx = text.toLowerCase().indexOf(prefix.toLowerCase())
        if(idx < 0) return _escapeHtml(text)

        const before = _escapeHtml(text.slice(0, idx))
        const match = _escapeHtml(text.slice(idx, idx + prefix.length))
        const after = _escapeHtml(text.slice(idx + prefix.length))
        return before + "<font color=\"" + ThemeManager.primary1 + "\"><b>" + match + "</b></font>" + after
    }

    function _dotColor(kind)
    {
        if(kind === "player") return ThemeManager.good
        if(kind === "offline") return ThemeManager.contrastDull
        if(kind === "selector") return ThemeManager.primary1
        if(kind === "registry") return ThemeManager.warning
        if(kind === "snippet") return ThemeManager.contrastDull
        return ThemeManager.primary0
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "consoleSuggestions"
    padding: 6
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutsideParent
    focus: false

    readonly property int _rowHeight: 32
    readonly property bool _hasTokens: paramTokens ? paramTokens.length > 0 : false
    readonly property int _headerHeight: (headerTitle.length > 0 || _hasTokens) ? 28 : 0
    readonly property int _maxListHeight: _rowHeight * 8
    readonly property int _itemCount: items ? items.length : 0
    height: Math.min(_itemCount * _rowHeight, _maxListHeight) + _headerHeight + padding * 2

    onItemsChanged:
    {
        suggestionList.currentIndex = 0
        if(items && items.length > 0) suggestionList.positionViewAtBeginning()
    }

    //-----------------------------------------------------------------------
    // Visual Setup
    //-----------------------------------------------------------------------
    background: ContainerRect
    {
        color: ThemeManager.surface2
        border.color: ThemeManager.surface3
        radius: ThemeManager.outerRadiusPx
    }

    contentItem: ColumnLayout
    {
        spacing: 4

        Item /* Parameter Context Header */
        {
            Layout.fillWidth: true
            Layout.preferredHeight: 24
            visible: root._headerHeight > 0

            RowLayout
            {
                anchors.fill: parent
                anchors.leftMargin: 8
                anchors.rightMargin: 8
                spacing: 8

                Row /* Live Parameter Syntax Tokens */
                {
                    visible: root._hasTokens
                    Layout.alignment: Qt.AlignVCenter
                    Layout.maximumWidth: root.availableWidth * 0.7
                    spacing: 4
                    clip: true

                    Repeater
                    {
                        model: root.paramTokens

                        Rectangle
                        {
                            required property string modelData
                            required property int index
                            readonly property bool isActive: index === root.activeTokenIndex

                            implicitWidth: tokenText.implicitWidth + (isActive ? 12 : 4)
                            implicitHeight: 20
                            width: implicitWidth
                            height: implicitHeight
                            radius: 6
                            color: isActive ? ThemeManager.primaryFill : "transparent"

                            StyledText
                            {
                                id: tokenText
                                anchors.centerIn: parent
                                text: parent.modelData
                                font.family: ThemeManager.monoFont
                                font.pixelSize: 12
                                font.weight: parent.isActive ? Font.DemiBold : Font.Normal
                                color: parent.isActive ? ThemeManager.primary1
                                     : parent.index === 0 ? ThemeManager.contrast
                                     : ThemeManager.contrastDull
                            }
                        }
                    }
                }

                StyledText /* Header Title or Active Parameter Description */
                {
                    Layout.fillWidth: true
                    Layout.alignment: Qt.AlignVCenter
                    horizontalAlignment: root._hasTokens ? Text.AlignRight : Text.AlignLeft
                    text: root._hasTokens ? root.activeDescription : root.headerTitle
                    font.pixelSize: 11
                    font.weight: root._hasTokens ? Font.Normal : Font.DemiBold
                    color: ThemeManager.contrastDull
                    elide: Text.ElideRight
                }

                StyledText
                {
                    visible: !root._hasTokens && root._itemCount > 0
                    text: qsTr("↑↓ Navigate  ·  Tab Accept  ·  Esc Dismiss")
                    font.pixelSize: 10
                    color: ThemeManager.contrastDull
                    opacity: 0.8
                }
            }

            Rectangle
            {
                visible: root._itemCount > 0
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 1
                color: ThemeManager.surface3
            }
        }

        ListView
        {
            id: suggestionList
            visible: root._itemCount > 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            model: root.items
            boundsBehavior: Flickable.StopAtBounds
            highlightMoveDuration: 0

            ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

            delegate: ItemDelegate
            {
                id: row
                required property var modelData
                required property int index

                readonly property bool isSelected: suggestionList.currentIndex === index
                readonly property string itemKind: modelData.kind || "option"
                readonly property string itemDetail: modelData.detail || ""

                width: ListView.view ? ListView.view.width : implicitWidth
                height: root._rowHeight
                hoverEnabled: true
                focusPolicy: Qt.NoFocus
                padding: 0
                background: null

                onClicked: root.suggestionAccepted(index)

                contentItem: Rectangle
                {
                    radius: ThemeManager.innerRadiusPx
                    color: row.isSelected ? ThemeManager.surface1
                         : row.hovered ? Qt.rgba(ThemeManager.surface1.r, ThemeManager.surface1.g, ThemeManager.surface1.b, 0.55)
                         : "transparent"

                    Behavior on color { StyledColorAnimation {} }

                    RowLayout
                    {
                        anchors.fill: parent
                        anchors.leftMargin: 10
                        anchors.rightMargin: 8
                        spacing: 8

                        Rectangle /* Category Dot */
                        {
                            Layout.alignment: Qt.AlignVCenter
                            width: 7
                            height: 7
                            radius: 3.5
                            color: root._dotColor(row.itemKind)
                        }

                        Text /* Completion Text with Match Highlight */
                        {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignVCenter
                            textFormat: Text.RichText
                            text: root._highlightedText(row.modelData.text)
                            color: ThemeManager.contrast
                            font.family: ThemeManager.monoFont
                            font.pixelSize: 12
                            elide: Text.ElideRight
                        }

                        Rectangle /* Online / Offline Status Pill */
                        {
                            visible: row.itemKind === "player" || row.itemKind === "offline"
                            Layout.alignment: Qt.AlignVCenter
                            implicitWidth: statusPillLabel.implicitWidth + 12
                            implicitHeight: 18
                            radius: 9
                            color: row.itemKind === "player" ? ThemeManager.goodFill : ThemeManager.surface1
                            border.width: row.itemKind === "offline" ? 1 : 0
                            border.color: ThemeManager.surface3

                            StyledText
                            {
                                id: statusPillLabel
                                anchors.centerIn: parent
                                text: row.itemDetail
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: row.itemKind === "player" ? ThemeManager.good : ThemeManager.contrastDull
                            }
                        }

                        StyledText /* General Detail Label */
                        {
                            visible: row.itemKind !== "player" && row.itemKind !== "offline" && row.itemDetail.length > 0
                            Layout.alignment: Qt.AlignVCenter
                            Layout.maximumWidth: Math.max(80, root.width * 0.38)
                            text: row.itemDetail
                            font.pixelSize: 11
                            color: ThemeManager.contrastDull
                            elide: Text.ElideRight
                        }

                        Rectangle /* Tab Keycap Hint */
                        {
                            visible: row.isSelected
                            Layout.alignment: Qt.AlignVCenter
                            implicitWidth: tabHint.implicitWidth + 10
                            implicitHeight: 18
                            radius: 5
                            color: ThemeManager.surface2
                            border.width: 1
                            border.color: ThemeManager.surface3

                            StyledText
                            {
                                id: tabHint
                                anchors.centerIn: parent
                                text: qsTr("Tab")
                                font.family: ThemeManager.monoFont
                                font.pixelSize: 10
                                color: ThemeManager.contrastDull
                            }
                        }
                    }
                }
            }
        }
    }
}
