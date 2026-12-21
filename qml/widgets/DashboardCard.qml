//---------------------------------------------------------------------------
// Filename: DashboardCard.qml
// Author: Charles Bassani
// Description: Titled card grouping related settings on a dashboard tab
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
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
    property int titlePixelSize: 17
    property string iconSource: ""     //Optional icon before the title

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    default property alias content: column.data
    property alias headerContent: titleRow.data     //Extra items after the title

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

        StyledRowLayout /* Title Row */
        {
            id: titleRow

            SvgIcon /* Title Icon */
            {
                visible: root.iconSource.length > 0
                size: 18
                color: ThemeManager.contrastDull
                source: root.iconSource
            }

            StyledText /* Title */
            {
                text: root.title
                color: root.titleColor
                font.pixelSize: root.titlePixelSize
                font.weight: Font.DemiBold
            }
        }

        Separator {}
    }
}
