//---------------------------------------------------------------------------
// Filename: ModListView.qml
// Author: Charles Bassani
// Description: Scrolling list of mods; rows slide in when added and make room
//              for the scroll bar
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ListView
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    readonly property real rowWidth: width - (contentHeight > height ? 12 : 0)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    clip: true
    spacing: ThemeManager.contentSpacingPx
    boundsBehavior: Flickable.StopAtBounds

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ScrollBar.vertical: ScrollBar { policy: ScrollBar.AsNeeded }

    add: Transition
    {
        ParallelAnimation
        {
            StyledNumberAnimation { property: "opacity"; from: 0; to: 1 }
            StyledNumberAnimation { property: "x"; from: 24; to: 0 }
        }
    }

    displaced: Transition { StyledNumberAnimation { properties: "x,y" } }
}
