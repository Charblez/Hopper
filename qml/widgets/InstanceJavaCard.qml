//---------------------------------------------------------------------------
// Filename: InstanceJavaCard.qml
// Author: Charles Bassani
// Description: Stages a server's or client's Java runtime, memory and JVM
//              arguments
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
    required property GameInstance instance
    property bool wide: false     //Side by side with another card
    property bool locked: false   //Nothing can be changed right now

    readonly property var changes:
    {
        let parts = []
        if(javaPicker.path !== root.instance.javaBinary) parts.push(qsTr("Java runtime"))
        if(Number(memoryEditor.minimumText) !== root.instance.javaXms
           || Number(memoryEditor.maximumText) !== root.instance.javaXmx) parts.push(qsTr("Memory"))
        if(argsField.text !== root._joinArgs(root.instance.javaArgs)) parts.push(qsTr("JVM arguments"))
        return parts
    }
    readonly property bool valid: memoryEditor.valid && !locked
    readonly property string problem: locked ? _lockedText : memoryEditor.problem

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property string _lockedText: qsTr("Java can't change while the client is in use.")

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
        javaPicker.path = root.instance.javaBinary
        memoryEditor.setRange(root.instance.javaXms, root.instance.javaXmx)
        argsField.text = root._joinArgs(root.instance.javaArgs)
    }

    function save()
    {
        if(!controls.saveJava(javaPicker.path, Number(memoryEditor.minimumText),
                              Number(memoryEditor.maximumText), argsField.text)) return false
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
    headerContent: [
        HorizontalSpacer {},

        StyledText
        {
            text: root.locked ? root._lockedText : ""
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
        }
    ]

    InstanceControls
    {
        id: controls
        instance: root.instance
    }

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
            automatic: root.instance.isClient
            enabled: !root.locked
            minecraftVersion: root.instance.versionInfo.version
        }
    }

    MemoryRangeEditor
    {
        id: memoryEditor
        enabled: !root.locked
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
            enabled: !root.locked
            Layout.fillWidth: true
            placeholderText: "-XX:+UseG1GC"
        }
    }

    VerticalSpacer { visible: root.wide }
}
