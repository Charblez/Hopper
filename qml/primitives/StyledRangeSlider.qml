//---------------------------------------------------------------------------
// Filename: StyledRangeSlider.qml
// Author: Charles Bassani
// Description: Styled slider with two handles
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
RangeSlider
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property color rangeColor: ThemeManager.primary0
    property string firstToolTip: ""
    property string secondToolTip: ""

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 24

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    component Handle: Rectangle
    {
        id: handle
        required property bool pressed
        required property bool hovered
        required property string toolTipText

        width: 18
        height: 18
        radius: 9
        color: pressed ? ThemeManager.primary0 : ThemeManager.surface2
        border.color: ThemeManager.primary0
        border.width: 2

        StyledToolTip
        {
            visible: handle.pressed || handle.hovered
            text: handle.toolTipText
        }
    }

    background: Rectangle
    {
        x: root.leftPadding
        y: root.topPadding + root.availableHeight / 2 - height / 2
        width: root.availableWidth
        height: 6
        radius: 3
        color: ThemeManager.surface2

        Rectangle /* Active range fill */
        {
            x: root.first.visualPosition * parent.width
            width: Math.max(0, (root.second.visualPosition - root.first.visualPosition) * parent.width)
            height: parent.height
            radius: 3
            color: root.rangeColor
        }
    }

    first.handle: Handle
    {
        x: root.leftPadding + root.first.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2
        pressed: root.first.pressed
        hovered: root.first.hovered
        toolTipText: root.firstToolTip
    }

    second.handle: Handle
    {
        x: root.leftPadding + root.second.visualPosition * (root.availableWidth - width)
        y: root.topPadding + root.availableHeight / 2 - height / 2
        pressed: root.second.pressed
        hovered: root.second.hovered
        toolTipText: root.secondToolTip
    }
}
