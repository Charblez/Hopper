//---------------------------------------------------------------------------
// Filename: PageTabStack.qml
// Author: Charles Bassani
// Description: Loads each of a page's tabs on its first visit and keeps it
//              alive, with its drafts and scroll position
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StackLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property var tabs: []    //Objects with a component

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    Layout.fillWidth: true
    Layout.fillHeight: true

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Repeater
    {
        model: root.tabs

        Loader
        {
            id: tabLoader
            required property var modelData
            required property int index
            active: false
            sourceComponent: modelData.component

            function activateIfCurrent() { if(root.currentIndex === index) active = true }
            Component.onCompleted: activateIfCurrent()
            Connections
            {
                target: root
                function onCurrentIndexChanged() { tabLoader.activateIfCurrent() }
            }
        }
    }
}
