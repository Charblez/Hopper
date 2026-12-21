//---------------------------------------------------------------------------
// Filename: ModCrumb.qml
// Author: Charles Bassani
// Description: One breadcrumb segment; earlier segments navigate back when
//              clicked
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledText
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool current: false

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal activated()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    font: ThemeManager.subheadingFont
    textFormat: Text.PlainText
    color: root.current || crumbHover.hovered ? ThemeManager.contrast : ThemeManager.contrastDull

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler
    {
        id: crumbHover
        enabled: !root.current
        cursorShape: Qt.PointingHandCursor
    }

    TapHandler
    {
        enabled: !root.current
        onTapped: root.activated()
    }
}
