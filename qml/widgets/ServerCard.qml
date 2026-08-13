//---------------------------------------------------------------------------
// Filename: .qml
// Author: Charles Bassani
// Description:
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
    required property Server server

    implicitWidth: 100
    implicitHeight: 200

    color: ThemeManager.surface2


    ColumnLayout
    {
        anchors.fill: parent

        Text
        {
            text: server.name
            color: ThemeManager.contrast
        }

        Text
        {
            text:
            {
                switch(server.status)
                {
                    case Server.GENERATING: return "Generating"
                    case Server.DOWN: return "Down"
                    case Server.STARTING: return "Starting"
                    case Server.RUNNING: return "Running"
                    case Server.STOPPING: return "Stopping"
                    case Server.CRASHED: return "Crashed"
                    case Server.BROKEN: return "Broken"
                    case Server.GENERATING: return "Generating"
                    case Server.PENDING_ACTION: return "Pending Action"
                    case Server.NONE: return "None"
                }
            }
        }
    }
}
