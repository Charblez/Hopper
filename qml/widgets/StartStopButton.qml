//---------------------------------------------------------------------------
// Filename: StartStopButton.qml
// Author: Charles Bassani
// Description: Button for starting and stopping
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
StyledButton
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool startable: true
    property bool stoppable: false

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal start()
    signal stop()

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    backgroundColor: root.startable ? ThemeManager.good : ThemeManager.bad
    backgroundColorHovered: backgroundColor
    backgroundColorClicked: backgroundColor
    borderWidth: 0
    iconSource: root.startable ? "../../rsc/icons/play.svg" : "../../rsc/icons/stop.svg"
    iconSize: 24
    enabled: opacity > 0

    onClicked:
    {
        if(root.startable) start()
        else if(root.stoppable) stop()
    }

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on opacity { StyledNumberAnimation {} }
}
