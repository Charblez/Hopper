//---------------------------------------------------------------------------
// Filename: ExpandableSection.qml
// Author: Charles Bassani
// Description: Section that can collapse
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Effects
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    clip: true
    implicitHeight: open && contentContainer.children.length > 0
                        ? (contentContainer.children[0].implicitHeight || contentContainer.children[0].height)
                        : 0

    visible: implicitHeight > 0 || open

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Item
    {
        id: contentContainer
        anchors.left: parent.left
        anchors.right: parent.right
    }


    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on implicitHeight
    {
        NumberAnimation
        {
            duration: root.transitionTime
            easing.type: Easing.InOutQuad
        }
    }

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias contentItem: contentContainer.data

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool open: false
    property int transitionTime: ThemeManager.transitionTime
}
