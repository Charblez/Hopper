//---------------------------------------------------------------------------
// Filename: ServerJavaCard.qml
// Author: Charles Bassani
// Description: Stages a server's Java runtime, memory and JVM arguments
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
DashboardCard
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property Server server
    property bool wide: false     //Side by side with another card

    readonly property var changes:
    {
        let parts = []
        if(javaPicker.path !== root.server.javaBinary) parts.push(qsTr("Java runtime"))
        if(Number(memoryEditor.minimumText) !== root.server.javaXms
           || Number(memoryEditor.maximumText) !== root.server.javaXmx) parts.push(qsTr("Memory"))
        if(argsField.text !== root._joinArgs(root.server.javaArgs)) parts.push(qsTr("JVM arguments"))
        return parts
    }
    readonly property bool valid: memoryEditor.valid
    readonly property string problem: memoryEditor.problem

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    //Quotes arguments with spaces so the text splits back the same way
    function _joinArgs(args)
    {
        return args.filter(arg => arg.trim().length > 0)
                   .map(arg => arg.indexOf(" ") >= 0 ? "\"" + arg + "\"" : arg)
                   .join(" ")
    }

    function restore()
    {
        javaPicker.path = root.server.javaBinary
        memoryEditor.setRange(root.server.javaXms, root.server.javaXmx)
        argsField.text = root._joinArgs(root.server.javaArgs)
    }

    function save()
    {
        if(!ServerManager.updateJavaSettings(root.server.id, javaPicker.path,
                                             Number(memoryEditor.minimumText), Number(memoryEditor.maximumText),
                                             argsField.text)) return false
        restore()
        return true
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    title: qsTr("Java & memory")
    iconSource: "../../rsc/icons/cpu.svg"
    Component.onCompleted: restore()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledColumnLayout /* Runtime + Compatibility Badge */
    {
        Layout.fillWidth: true
        spacing: 6

        StyledRowLayout
        {
            Layout.fillWidth: true
            spacing: 8

            StyledText
            {
                text: qsTr("Runtime")
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            Rectangle
            {
                implicitWidth: compatLabel.implicitWidth + 14
                implicitHeight: 20
                radius: 10
                color: javaPicker.hasIssue ? ThemeManager.warningFill : ThemeManager.goodFill

                StyledText
                {
                    id: compatLabel
                    anchors.centerIn: parent
                    font: ThemeManager.captionFont
                    text: javaPicker.hasIssue ? qsTr("Check runtime") : qsTr("Compatible")
                    color: javaPicker.hasIssue ? ThemeManager.warning : ThemeManager.good
                }
            }

            HorizontalSpacer {}
        }

        JavaRuntimePicker
        {
            id: javaPicker
            objectName: "serverJavaRuntime"
            Layout.fillWidth: true
            minecraftVersion: root.server.versionInfo.version
        }
    }

    MemoryRangeEditor
    {
        id: memoryEditor
        Layout.fillWidth: true
    }

    StyledColumnLayout /* Persistent JVM Arguments */
    {
        Layout.fillWidth: true
        spacing: 4

        StyledRowLayout
        {
            spacing: 6

            HoverHandler { id: jvmArgsHover }

            SvgIcon
            {
                source: "../../rsc/icons/tune.svg"
                size: 14
                color: ThemeManager.contrastDull
            }

            StyledText
            {
                text: qsTr("JVM arguments")
                font: ThemeManager.captionFont
                color: ThemeManager.contrastDull
            }

            StyledToolTip
            {
                visible: jvmArgsHover.hovered
                text: qsTr("Extra Java flags applied on every start")
            }
        }

        StyledTextField
        {
            id: argsField
            Layout.fillWidth: true
            placeholderText: "-XX:+UseG1GC"
        }
    }

    VerticalSpacer { visible: root.wide }
}
