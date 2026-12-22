//---------------------------------------------------------------------------
// Filename: PlayerSkinView.qml
// Author: Charles Bassani
// Description: Front view of a player's skin with its outer layer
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
    property url skin: ""
    property bool slim: false     //Three pixel wide arms

    readonly property bool ready: head.status === Image.Ready

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    //Whole pixels keep the squares equal
    readonly property int _pixel: Math.max(1, Math.floor(Math.min(width / 16, height / 32)))
    readonly property bool _legacy: sheet.implicitHeight === 32
    readonly property int _arm: slim ? 3 : 4

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Reusable Body Part Component
    //-----------------------------------------------------------------------
    //Positions and sizes are in skin pixels
    component Part: Image
    {
        required property rect area
        required property point at
        x: at.x * root._pixel
        y: at.y * root._pixel
        width: area.width * root._pixel
        height: area.height * root._pixel
        source: root.skin
        sourceClipRect: area
        smooth: false
        asynchronous: true
    }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Image /* Whole Sheet, for its Size */
    {
        id: sheet
        visible: false
        source: root.skin
        asynchronous: true
    }

    Item /* Figure */
    {
        anchors.centerIn: parent
        width: root._pixel * 16
        height: root._pixel * 32
        visible: root.ready

        Part { area: Qt.rect(4, 20, 4, 12); at: Qt.point(4, 20) }                    //Right leg
        Part { area: Qt.rect(20, 20, 8, 12); at: Qt.point(4, 8) }                    //Body
        Part { area: Qt.rect(44, 20, root._arm, 12); at: Qt.point(4 - root._arm, 8) }    //Right arm

        //Skins from before 1.8 reuse the right limbs and only have a hat
        Part
        {
            area: root._legacy ? Qt.rect(4, 20, 4, 12) : Qt.rect(20, 52, 4, 12)
            at: Qt.point(8, 20)
            mirror: root._legacy
        }
        Part
        {
            area: root._legacy ? Qt.rect(44, 20, 4, 12) : Qt.rect(36, 52, root._arm, 12)
            at: Qt.point(12, 8)
            mirror: root._legacy
        }

        Item /* Outer Layer */
        {
            visible: !root._legacy
            Part { area: Qt.rect(4, 36, 4, 12); at: Qt.point(4, 20) }
            Part { area: Qt.rect(4, 52, 4, 12); at: Qt.point(8, 20) }
            Part { area: Qt.rect(20, 36, 8, 12); at: Qt.point(4, 8) }
            Part { area: Qt.rect(44, 36, root._arm, 12); at: Qt.point(4 - root._arm, 8) }
            Part { area: Qt.rect(52, 52, root._arm, 12); at: Qt.point(12, 8) }
        }

        Part { id: head; area: Qt.rect(8, 8, 8, 8); at: Qt.point(4, 0) }
        Part { area: Qt.rect(40, 8, 8, 8); at: Qt.point(4, 0) }                      //Hat
    }
}
