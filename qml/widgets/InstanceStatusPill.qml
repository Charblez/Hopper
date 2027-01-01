//---------------------------------------------------------------------------
// Filename: InstanceStatusPill.qml
// Author: Charles Bassani
// Description: Widget for displaying a server's or client's current status
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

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
    color: _theme.fill
    border.color: _theme.color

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
        font: ThemeManager.captionFont
        text: _theme.text
        color: _theme.color
    }

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function _clientTheme(currentStatus)
    {
        switch(currentStatus)
        {
            case Client.STOPPED:        return { text: qsTr("Ready"),     color: ThemeManager.contrastDull, fill: ThemeManager.surface2 };
            case Client.PREPARING:      return { text: qsTr("Preparing"), color: ThemeManager.warning, fill: ThemeManager.warningFill };
            case Client.RUNNING:        return { text: qsTr("Running"),   color: ThemeManager.good,    fill: ThemeManager.goodFill };
            case Client.CRASHED:        return { text: qsTr("Crashed"),   color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            case Client.BROKEN:         return { text: qsTr("Broken"),    color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            default:                    return { text: qsTr("None"),      color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
        }
    }

    function _serverTheme(currentStatus)
    {
        switch(currentStatus)
        {
            case Server.STOPPED:        return { text: "Stopped",        color: ThemeManager.bad,     fill: ThemeManager.badFill };
            case Server.STARTING:       return { text: "Starting",       color: ThemeManager.warning, fill: ThemeManager.warningFill };
            case Server.RUNNING:        return { text: "Running",        color: ThemeManager.good,    fill: ThemeManager.goodFill };
            case Server.STOPPING:       return { text: "Stopping",       color: ThemeManager.warning, fill: ThemeManager.warningFill };
            case Server.CRASHED:        return { text: "Crashed",        color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            case Server.BROKEN:         return { text: "Broken",         color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
            case Server.GENERATING:     return { text: "Generating",     color: ThemeManager.good,    fill: ThemeManager.goodFill };
            case Server.PENDING_EULA:   return { text: "Pending EULA", color: ThemeManager.warning, fill: ThemeManager.warningFill };
            default:                    return { text: "None",           color: ThemeManager.danger,  fill: ThemeManager.dangerFill };
        }
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property GameInstance instance

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property var _theme: instance.isClient ? _clientTheme(instance.status) : _serverTheme(instance.status)
}
