//---------------------------------------------------------------------------
// Filename: NewServerJavaSection.qml
// Author: Charles Bassani
// Description: Collapsible Java runtime, memory and JVM argument choices for
//              a new server
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ExpandableSection
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property DefaultsSettings defaults
    property string minecraftVersion: ""
    readonly property bool valid: !(javaRamContainer.xmsEmpty
                                    || javaRamContainer.xmxEmpty
                                    || javaRamContainer.xmsGreater)
    readonly property bool modified: +javaXmsTF.text !== defaults.javaXms
                                     || +javaXmxTF.text !== defaults.javaXmx
                                     || javaArgsTF.text !== defaults.javaArgs
                                     || javaPicker.path !== defaults.javaBinary

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias minimumRam: javaXmsTF.text
    property alias maximumRam: javaXmxTF.text
    property alias javaArgs: javaArgsTF.text
    property alias javaPath: javaPicker.path

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function reset()
    {
        javaArgsTF.text = defaults.javaArgs
        javaXmsTF.text = defaults.javaXms
        javaXmxTF.text = defaults.javaXmx
        javaPicker.path = defaults.javaBinary
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: ColumnLayout
    {
        anchors.fill: parent
        spacing: ThemeManager.contentSpacingPx

        SectionHeader { text: "Java" }

        StyledText
        {
            text: "Runtime"
        }

        JavaRuntimePicker
        {
            id: javaPicker
            Layout.fillWidth: true
            minecraftVersion: root.minecraftVersion
        }

        StyledRowLayout /* Min & Max RAM */
        {
            id: javaRamContainer
            Layout.fillWidth: true

            readonly property bool xmsEmpty: javaXmsTF.text.length === 0
            readonly property bool xmxEmpty: javaXmxTF.text.length === 0
            readonly property bool xmsGreater: +javaXmsTF.text > +javaXmxTF.text

            StyledColumnLayout /* Min RAM */
            {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                StyledText
                {
                    text: javaRamContainer.xmsEmpty ? "Min RAM (MB) Empty"
                                                    : javaRamContainer.xmsGreater ? "Higher than Max RAM"
                                                    : "Min RAM (MB)"
                    color: javaRamContainer.xmsEmpty || javaRamContainer.xmsGreater ? ThemeManager.bad : ThemeManager.contrast
                }

                StyledTextField
                {
                    id: javaXmsTF
                    Layout.fillWidth: true
                    text: root.defaults.javaXms
                    placeholderText: "Min"

                    validator: IntValidator
                    {
                        bottom: 1
                        top: 2147483647
                    }
                }
            }

            StyledColumnLayout /* Max RAM */
            {
                Layout.fillWidth: true
                Layout.preferredWidth: 1

                StyledText
                {
                    text: javaRamContainer.xmxEmpty ? "Max RAM (MB) Empty"
                                                    : javaRamContainer.xmsGreater ? "Lower than Min RAM"
                                                    : "Max RAM (MB)"
                    color: javaRamContainer.xmxEmpty || javaRamContainer.xmsGreater ? ThemeManager.bad : ThemeManager.contrast
                }

                StyledTextField
                {
                    id: javaXmxTF
                    objectName: "newServerMaxRam"
                    Layout.fillWidth: true
                    text: root.defaults.javaXmx
                    placeholderText: "Max"

                    validator: IntValidator
                    {
                        bottom: 1
                        top: 2147483647
                    }
                }
            }
        }

        /* JVM Args */
        StyledText
        {
            text: "Custom JVM Args"
        }

        StyledTextField
        {
            id: javaArgsTF
            Layout.fillWidth: true
            placeholderText: "No Args"
            text: root.defaults.javaArgs
        }
    }
}
