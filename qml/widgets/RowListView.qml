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
    property real wheelSpeed: 1.0

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    clip: true
    spacing: ThemeManager.contentSpacingPx
    boundsBehavior: Flickable.StopAtBounds
    maximumFlickVelocity: 2500 * Math.max(1.0, root.wheelSpeed)

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ScrollBar.vertical: ScrollBar { id: scrollBar; policy: ScrollBar.AsNeeded }

    WheelHandler
    {
        enabled: root.wheelSpeed !== 1.0
        orientation: Qt.Vertical
        blocking: true
        onWheel: (event) =>
        {
            const maxY = Math.max(0, root.contentHeight - root.height)
            if(maxY <= 0) return

            //Touchpads provide pixel deltas; notched mouse wheels provide angle deltas
            if(event.pixelDelta.y !== 0)
            {
                root.cancelFlick()
                root.contentY = Math.max(0, Math.min(maxY, root.contentY - event.pixelDelta.y * root.wheelSpeed))
                event.accepted = true
                return
            }

            if(event.angleDelta.y === 0) return

            //Qt's default wheel flick distance per notch is wheelScrollLines * 24
            const baseStep = Math.max(1, Qt.styleHints.wheelScrollLines) * 24 * root.wheelSpeed
            const distance = (event.angleDelta.y / 120.0) * baseStep
            const direction = distance > 0 ? 1 : -1

            //flick() takes positive yVelocity to decrease contentY; verticalVelocity has the opposite sign
            const flickVelocity = -root.verticalVelocity
            const currentVelocity = (flickVelocity * direction > 0) ? flickVelocity : 0
            const addedEnergy = 2 * root.flickDeceleration * Math.abs(distance)
            const nextVelocity = direction * Math.sqrt(currentVelocity * currentVelocity + addedEnergy)
            root.flick(0, Math.max(-root.maximumFlickVelocity, Math.min(root.maximumFlickVelocity, nextVelocity)))
            event.accepted = true
        }
    }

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
