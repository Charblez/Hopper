//---------------------------------------------------------------------------
// Filename: StyledText.qml
// Author: Charles Bassani
// Description: Styled text component
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Text
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    font.family: ThemeManager.font
    font.weight: Font.DemiBold
    font.pixelSize: 13
    color: ThemeManager.contrast
    elide: Text.ElideRight
    visible: root.text.length !== 0 && opacity > 0.0

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on color { StyledColorAnimation {} }
    Behavior on opacity { StyledNumberAnimation {} }
}
