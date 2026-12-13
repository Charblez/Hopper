//---------------------------------------------------------------------------
// Filename: DashboardCard.qml
// Author: Charles Bassani
// Description: Titled card grouping related settings on a dashboard tab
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
    property string title
    property color titleColor: ThemeManager.contrast

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    default property alias content: column.data

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    implicitHeight: column.implicitHeight + ThemeManager.contentSpacingPx * 4
    color: ThemeManager.surface1

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout
    {
        id: column
        anchors.fill: parent
        anchors.margins: ThemeManager.contentSpacingPx * 2
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledText /* Title */
        {
            text: root.title
            color: root.titleColor
            font.pixelSize: 17
            font.weight: Font.DemiBold
        }

        Separator {}
    }
}
