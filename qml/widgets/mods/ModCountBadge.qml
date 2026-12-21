//---------------------------------------------------------------------------
// Filename: ModCountBadge.qml
// Author: Charles Bassani
// Description: Pill with the number of installed mods or plugins
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Rectangle
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int count: 0

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 18
    implicitWidth: Math.max(implicitHeight, badgeLabel.implicitWidth + 12)
    radius: implicitHeight / 2
    color: ThemeManager.surface2
    border.width: ThemeManager.borderWidthPx
    border.color: ThemeManager.surface3

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText
    {
        id: badgeLabel
        anchors.centerIn: parent
        text: String(root.count)
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }
}
