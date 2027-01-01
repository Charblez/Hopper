//---------------------------------------------------------------------------
// Filename: SideBarBrand.qml
// Author: Charles Bassani
// Description: Hopper's logo and name; only the logo while collapsed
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
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitHeight: 36

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Image
    {
        id: brandLogo
        width: 30
        height: 30
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: root.collapsed ? (parent.width - width) / 2
                                           : ThemeManager.contentSpacingPx
        source: "../../rsc/icons/hopper.svg"
        sourceSize.width: 60
        sourceSize.height: 60
        fillMode: Image.PreserveAspectFit
        smooth: true
        mipmap: true

        Behavior on anchors.leftMargin { StyledNumberAnimation {} }
    }

    StyledText
    {
        text: qsTr("Hopper")
        font: ThemeManager.subheadingFont
        color: ThemeManager.contrast
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: brandLogo.right
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.right: parent.right
        elide: Text.ElideRight
        opacity: root.collapsed ? 0.0 : 1.0

        Behavior on opacity { StyledNumberAnimation {} }
    }
}
