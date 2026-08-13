//---------------------------------------------------------------------------
// Filename: VersionComboItem.qml
// Author: Charles Bassani
// Description: Combo item for versions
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

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Rectangle
    {
        anchors.fill: parent
        radius: ThemeManager.innerRadiusPx
        color: root.selected || root.hovered ? backgroundColorSelected
                                             : backgroundColor

        Behavior on color { ColorAnimation { duration: ThemeManager.transitionTime } }

        RowLayout
        {
            anchors.fill: parent
            anchors.leftMargin: 8
            anchors.rightMargin: 8

            Text
            {
               text: versionInfo.version
               color: ThemeManager.contrast
               font.family: ThemeManager.font
               font.pixelSize: 12
               Layout.fillWidth: true
            }

            Text
            {
                font.family: ThemeManager.font
                font.pixelSize: 12

                text:
                {
                    switch(versionInfo.releaseType)
                    {
                        case VersionInfo.RELEASE: return "[RELEASE]"
                        case VersionInfo.SNAPSHOT: return "[SNAPSHOT]"
                        case VersionInfo.OLD_BETA: return "[OLD BETA]"
                        case VersionInfo.OLD_ALPHA: return "[OLD ALPHA]"
                        case VersionInfo.CUSTOM: return "[CUSTOM]"
                    }
                }

                color:
                {
                    switch(versionInfo.releaseType)
                    {
                        case VersionInfo.RELEASE: return ThemeManager.good
                        case VersionInfo.SNAPSHOT: return ThemeManager.warning
                        case VersionInfo.OLD_BETA: return "blue"
                        case VersionInfo.OLD_ALPHA: return "red"
                        case VersionInfo.CUSTOM: return "purple"
                    }
                }
            }
        }
    }

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property VersionInfo versionInfo
    property bool selected: false
    property bool hovered: false
    property color backgroundColor: ThemeManager.surface2
    property color backgroundColorSelected: ThemeManager.surface1
}
