//---------------------------------------------------------------------------
// Filename: ModEmptyState.qml
// Author: Charles Bassani
// Description: One 28px icon and one line, like the console's empty states
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string iconSource: ""
    property string message: ""
    property bool spinning: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    width: Math.min(parent ? parent.width - 48 : 420, 420)
    spacing: ThemeManager.contentSpacingPx

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Item /* Icon */
    {
        Layout.alignment: Qt.AlignHCenter
        implicitWidth: 28
        implicitHeight: 28

        SvgIcon
        {
            anchors.centerIn: parent
            size: 28
            source: root.iconSource
            color: ThemeManager.contrastDull
        }

        RotationAnimation on rotation
        {
            running: root.spinning && root.visible
            alwaysRunToEnd: true
            from: 0
            to: 360
            duration: 1100
            loops: Animation.Infinite
        }
    }

    StyledText /* Message */
    {
        Layout.fillWidth: true
        horizontalAlignment: Text.AlignHCenter
        text: root.message
        font.pixelSize: 15
        font.weight: Font.DemiBold
        color: ThemeManager.contrast
    }
}
