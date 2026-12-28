//---------------------------------------------------------------------------
// Filename: RowListView.qml
// Author: Charles Bassani
// Description: Scrolling list; rows slide in when added and make room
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
    readonly property real rowWidth: width - (scrollBar.size < 1.0 ? 12 : 0)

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
    ScrollBar.vertical: ScrollBar { id: scrollBar; policy: ScrollBar.AsNeeded }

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
