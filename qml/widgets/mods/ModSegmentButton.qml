//---------------------------------------------------------------------------
// Filename: ModSegmentButton.qml
// Author: Charles Bassani
// Description: One option of a compact text switch
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Button
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool selected: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: ThemeManager.fieldHeightPx - 8
    leftPadding: 10
    rightPadding: 10
    topPadding: 0
    bottomPadding: 0
    hoverEnabled: true
    focusPolicy: Qt.NoFocus

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        radius: Math.max(2, ThemeManager.innerRadiusPx - 2)
        color: root.selected ? ThemeManager.primaryFill
             : root.hovered ? ThemeManager.surface2
             : "transparent"

        Behavior on color { StyledColorAnimation {} }
    }

    contentItem: StyledText
    {
        text: root.text
        font: ThemeManager.captionFont
        horizontalAlignment: Text.AlignHCenter
        verticalAlignment: Text.AlignVCenter
        color: root.selected ? ThemeManager.primary1
             : root.hovered ? ThemeManager.contrast
             : ThemeManager.contrastDull
    }
}
