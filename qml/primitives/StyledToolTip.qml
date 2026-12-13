//---------------------------------------------------------------------------
// Filename: StyledToolTip.qml
// Author: Charles Bassani
// Description: Styled tooltip component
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
ToolTip
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int maximumWidth: 320

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    delay: 400
    padding: ThemeManager.contentSpacingPx
    width: Math.min(implicitContentWidth + leftPadding + rightPadding, maximumWidth)

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledText
    {
        text: root.text
        font.pixelSize: 12
        font.weight: Font.Normal
        wrapMode: Text.WordWrap
    }

    background: Rectangle
    {
        color: ThemeManager.surface2
        border.color: ThemeManager.surface3
        border.width: ThemeManager.borderWidthPx
        radius: ThemeManager.innerRadiusPx / 2
    }

    enter: Transition { StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 } }
    exit: Transition { StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 } }
}
