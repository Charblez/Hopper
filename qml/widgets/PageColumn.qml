//---------------------------------------------------------------------------
// Filename: PageColumn.qml
// Author: Charles Bassani
// Description: Centred column every page's content sits in
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property int maximumWidth: 1040

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    anchors.fill: parent
    anchors.leftMargin: Math.max(0, (parent.width - root.maximumWidth) / 2)
    anchors.rightMargin: anchors.leftMargin
}
