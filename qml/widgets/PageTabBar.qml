//---------------------------------------------------------------------------
// Filename: PageTabBar.qml
// Author: Charles Bassani
// Description: Row of tabs where only an accent bar marks the selected one
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property var tabs: []             //Objects with a name and an icon
    property int currentIndex: 0
    property string namePrefix: ""    //Tab objectNames are this plus the name

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal tabSelected(int index)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ButtonGroup { id: tabGroup }

    Repeater
    {
        model: root.tabs

        TabSelectorRadioButton
        {
            required property var modelData
            required property int index
            objectName: root.namePrefix + modelData.name
            text: modelData.name
            iconSource: modelData.icon
            iconSize: 16
            checked: root.currentIndex === index
            ButtonGroup.group: tabGroup
            onClicked: root.tabSelected(index)
        }
    }
}
