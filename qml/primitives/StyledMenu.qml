//---------------------------------------------------------------------------
// Filename: StyledMenu.qml
// Author: Charles Bassani
// Description: Styled context menu; actions show their icon and text
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Menu
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    padding: 4

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: ContainerRect
    {
        implicitWidth: 180
        color: ThemeManager.surface2
        border.color: ThemeManager.surface3
        radius: ThemeManager.innerRadiusPx
    }

    delegate: MenuItem
    {
        id: menuItem
        implicitHeight: 30
        leftPadding: 10
        rightPadding: 10
        indicator: null
        arrow: null

        background: Rectangle
        {
            radius: ThemeManager.innerRadiusPx
            color: menuItem.highlighted && menuItem.enabled ? ThemeManager.surface1 : "transparent"
        }

        contentItem: RowLayout
        {
            spacing: 8

            SvgIcon
            {
                Layout.alignment: Qt.AlignVCenter
                size: 14
                source: menuItem.icon.source.toString()
                color: menuItem.enabled ? ThemeManager.contrast : ThemeManager.contrastDull
            }

            StyledText
            {
                Layout.fillWidth: true
                Layout.alignment: Qt.AlignVCenter
                text: menuItem.text
                font: ThemeManager.captionFont
                color: menuItem.enabled ? ThemeManager.contrast : ThemeManager.contrastDull
            }
        }
    }
}
