//---------------------------------------------------------------------------
// Filename: ServerStatusPill.qml
// Author: Charles Bassani
// Description: Widget for displaying a servers current status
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
Rectangle
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    implicitHeight: ThemeManager.innerRadiusPx * 2
    implicitWidth: statusText.implicitWidth + (2 * ThemeManager.contentSpacingPx)
    border.width: ThemeManager.borderWidthPx
    radius: ThemeManager.innerRadiusPx
    color: getStatusTheme(status).fill
    border.color: getStatusTheme(status).color

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on implicitWidth
    {
        NumberAnimation
        {
            duration: ThemeManager.transitionTime
            easing.type: Easing.OutCubic
        }
    }

    Behavior on color { ColorAnimation { duration: ThemeManager.transitionTime } }
    Behavior on border.color { ColorAnimation { duration: ThemeManager.transitionTime } }


    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Text
    {
        id: statusText
        anchors.centerIn: parent
        font.family: ThemeManager.font
        font.weight: Font.DemiBold
        text: getStatusTheme(status).text
        color: getStatusTheme(status).color
    }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function getStatusTheme(currentStatus)
    {
        switch(currentStatus)
        {
            case Server.DOWN:           return { text: "Down",           color: ThemeManager.bad,     fill: ThemeManager.badFill };
            case Server.STARTING:       return { text: "Starting",       color: ThemeManager.warning, fill: ThemeManager.warningFill };
            case Server.RUNNING:        return { text: "Running",        color: ThemeManager.good,    fill: ThemeManager.goodFill };
            case Server.STOPPING:       return { text: "Stopping",       color: ThemeManager.warning, fill: ThemeManager.warningFill };
            case Server.CRASHED:        return { text: "Crashed",        color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            case Server.BROKEN:         return { text: "Broken",         color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            case Server.GENERATING:     return { text: "Generating",     color: ThemeManager.good,    fill: ThemeManager.goodFill };
            case Server.PENDING_ACTION: return { text: "Pending Action", color: ThemeManager.warning, fill: ThemeManager.warningFill };
            default:                    return { text: "None",           color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
        }
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property int status
}
