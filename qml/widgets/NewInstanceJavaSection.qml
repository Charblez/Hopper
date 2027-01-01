//---------------------------------------------------------------------------
// Filename: NewInstanceJavaSection.qml
// Author: Charles Bassani
// Description: Advanced memory and Java choices for a new server or client, opened
//              from a chevron row
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool open: false
    property string minecraftVersion: ""
    property bool automaticJava: false
    readonly property bool memoryValid: memoryEditor.valid

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias javaArgs: javaArgsTF.text
    property alias javaPath: javaPicker.path
    property alias minimumRam: memoryEditor.minimumText
    property alias maximumRam: memoryEditor.maximumText

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function setMemoryRange(minimumMb, maximumMb)
    {
        memoryEditor.setRange(minimumMb, maximumMb)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    spacing: 0

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    AbstractButton /* Chevron Row */
    {
        id: header
        objectName: "newInstanceAdvancedButton"
        Layout.fillWidth: true
        implicitHeight: 28
        hoverEnabled: true
        Accessible.name: qsTr("Advanced")
        onClicked: root.open = !root.open

        contentItem: StyledRowLayout
        {
            SvgIcon
            {
                size: 14
                source: "../../rsc/icons/chevron.svg"
                rotation: root.open ? 90 : 0
                color: header.hovered ? ThemeManager.contrast : ThemeManager.contrastDull

                Behavior on rotation { StyledNumberAnimation {} }
            }

            StyledText
            {
                text: qsTr("Advanced")
                color: header.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
            }

            StyledText /* Would go unseen while closed */
            {
                Layout.fillWidth: true
                horizontalAlignment: Text.AlignRight
                font: ThemeManager.captionFont
                color: ThemeManager.warning
                text: root.open ? "" : memoryEditor.problem || javaPicker.issue
            }

            HorizontalSpacer {}
        }
    }

    ExpandableSection
    {
        Layout.fillWidth: true
        open: root.open

        contentItem: StyledColumnLayout
        {
            anchors.left: parent.left
            anchors.right: parent.right
            spacing: 4

            MemoryRangeEditor
            {
                id: memoryEditor
                namePrefix: "newInstance"
                Layout.fillWidth: true
            }

            StyledText
            {
                Layout.topMargin: 4
                text: qsTr("Java runtime")
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            JavaRuntimePicker
            {
                id: javaPicker
                Layout.fillWidth: true
                minecraftVersion: root.minecraftVersion
                automatic: root.automaticJava
            }

            StyledText
            {
                Layout.topMargin: 4
                text: qsTr("JVM arguments")
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            StyledTextField
            {
                id: javaArgsTF
                Layout.fillWidth: true
                placeholderText: "-XX:+UseG1GC"
            }
        }
    }
}
