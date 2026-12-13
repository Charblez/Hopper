//---------------------------------------------------------------------------
// Filename: StyledCombo.qml
// Author: Charles Bassani
// Description: Styled combo box component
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
ComboBox
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int transitionTime: ThemeManager.transitionTime
    property int radius: ThemeManager.innerRadiusPx
    property int borderWidth: ThemeManager.borderWidthPx
    property int scrollBarWidth: 8
    property int scrollBarSpacing: ThemeManager.contentSpacingPx
    property int scrollBarMinimumHeight: 32
    property int contentSpacing: 0
    property Component selectedDelegate

    property color backgroundColor: ThemeManager.surface2
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorOpen: backgroundColor
    property color backgroundColorDisabled: backgroundColor

    property color iconColor: ThemeManager.contrastDull
    property color iconColorHovered: iconColor
    property color iconColorOpen: ThemeManager.contrast
    property color iconColorDisabled: iconColor

    property color borderColor: ThemeManager.surface3
    property color borderColorHovered: ThemeManager.primary0
    property color borderColorOpen: ThemeManager.primary0
    property color borderColorDisabled: backgroundColor

    property color scrollBarColor: ThemeManager.contrastDull
    property color scrollBarColorActive: scrollBarColor
    property color scrollBarColorHovered: scrollBarColor

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    property var _activeValue

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias iconSize: icon.size
    property alias iconSource: icon.source
    property alias iconRotation: icon.rotation

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function restoreCurrentIndex()
    {
        if(count === 0)
        {
            currentIndex = -1
            return
        }

        const index = indexOfValue(_activeValue)

        currentIndex = index >= 0 ? index : 0
        _activeValue = currentValue
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        //Only item models emit these; arrays and string lists don't
        target: root.model && typeof root.model.rowCount === "function" ? root.model : null
        ignoreUnknownSignals: true

        function onModelReset()
        {
            root.restoreCurrentIndex()
        }

        function onRowsInserted()
        {
            root.restoreCurrentIndex()
        }

        function onRowsRemoved()
        {
            root.restoreCurrentIndex()
        }

        function onLayoutChanged()
        {
            root.restoreCurrentIndex()
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    hoverEnabled: true
    leftPadding: ThemeManager.contentSpacingPx
    rightPadding: root.iconSize + ThemeManager.contentSpacingPx * 2
    onActivated: _activeValue = currentValue
    implicitHeight: ThemeManager.fieldHeightPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: Loader /* Selected Item */
    {
        id: selectedDisplayLoader
        sourceComponent: root.currentIndex >= 0 &&
                         root.currentValue !== undefined &&
                         root.currentValue !== null
                         ? root.selectedDelegate
                         : null
    }

    background: Rectangle /* Background */
    {
        id: background
        color: !root.enabled ? root.backgroundColorDisabled :
               popup.visible ? root.backgroundColorOpen :
               root.hovered ? root.backgroundColorHovered :
               root.backgroundColor

        border.color: !root.enabled ? root.borderColorDisabled :
                      popup.visible ? root.borderColorOpen :
                      root.hovered ? root.borderColorHovered :
                      root.borderColor

        border.width: root.borderWidth
        radius: root.radius

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }
    }

    popup: Popup /* Popup */
    {
        id: popup
        y: root.height + ThemeManager.contentSpacingPx
        padding: Math.max(root.borderWidth, radius / 2)
        implicitHeight: comboList.contentHeight + topPadding + bottomPadding
        height: Math.min(implicitHeight, 200)
        width: parent.width

        background: Rectangle /* Popup Background */
        {
            color: background.color
            border.color: background.border.color
            border.width: ThemeManager.borderWidthPx
            radius: root.radius

            Behavior on color { StyledColorAnimation {} }
            Behavior on border.color { StyledColorAnimation {} }
        }

        contentItem: Item /* Popup Container */
        {
            id: popupContent

            ListView /* Popup Contents */
            {
                id: comboList

                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                anchors.right: parent.right

                boundsBehavior: Flickable.StopAtBounds
                boundsMovement: Flickable.StopAtBounds

                highlightFollowsCurrentItem: false

                anchors.rightMargin: contentHeight > height
                                     ? root.scrollBarWidth + root.scrollBarSpacing
                                     : 0

                model: root.popup.visible ? root.delegateModel : null
                currentIndex: root.highlightedIndex

                spacing: root.contentSpacing
                clip: true

                ScrollBar.vertical: ScrollBar /* Scrollbar */
                {
                    id: scrollBar
                    parent: popupContent

                    x: popupContent.width - width
                    y: 0
                    width: root.scrollBarWidth
                    height: popupContent.height

                    policy: comboList.contentHeight > comboList.height
                            ? ScrollBar.AlwaysOn
                            : ScrollBar.AlwaysOff

                    minimumSize: Math.min(1.0, root.scrollBarMinimumHeight / Math.max(1, height))
                    background: null

                    contentItem: Rectangle
                    {
                        implicitWidth: root.scrollBarWidth

                        radius: width / 2

                        color: scrollBar.pressed ? root.scrollBarColorActive
                               : scrollBar.hovered ? root.scrollBarColorHovered
                               : root.scrollBarColor

                        Behavior on color { StyledColorAnimation {} }
                    }
                }
            }
        }

        enter: Transition { StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 } }
        exit: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
    }

    indicator: SvgIcon
    {
        id: icon

        anchors.right: parent.right
        anchors.rightMargin: ThemeManager.contentSpacingPx
        anchors.verticalCenter: parent.verticalCenter

        source: "../../rsc/icons/downArrow.svg"
        color: !root.enabled ? root.iconColorDisabled
               : popup.visible ? root.iconColorOpen
               : root.hovered ? root.iconColorHovered
               : root.iconColor

        rotation: popup.visible ? 180 : 0
    }
}
