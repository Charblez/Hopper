//---------------------------------------------------------------------------
// Filename: CommandIndexingSpinner.qml
// Author: Charles Bassani
// Description: Spins while the commands of a Minecraft version are indexed
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property bool running
    required property string minecraftVersion

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Item
    {
        anchors.centerIn: parent
        width: 14
        height: 14

        SvgIcon
        {
            anchors.centerIn: parent
            size: 14
            source: "../../rsc/icons/refresh.svg"
            color: ThemeManager.contrastDull
        }

        RotationAnimation on rotation
        {
            running: root.running
            from: 0
            to: 360
            duration: 1100
            loops: Animation.Infinite
        }
    }

    HoverHandler { id: indexingSpinnerHover }

    StyledToolTip
    {
        visible: indexingSpinnerHover.hovered
        text: qsTr("Indexing Minecraft %1 commands").arg(root.minecraftVersion)
    }
}
