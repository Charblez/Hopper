//---------------------------------------------------------------------------
// Filename: JavaRuntimePicker.qml
// Author: Charles Bassani
// Description: Chooses a java runtime from detected installs or a file
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Dialogs
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    //Empty means the system default (java on PATH), or when automatic that
    //Hopper picks a fitting runtime at launch
    property string path: ""
    property bool automatic: false

    //When set, warns about runtimes too old for this version
    property string minecraftVersion: ""

    readonly property bool hasIssue: issue.length > 0
    readonly property string issue: _rejection.length > 0 ? _rejection : _warning

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _picksItself: automatic && path.length === 0
    readonly property string _effectivePath: path.length > 0 || automatic ? path : "java"
    property string _rejection: ""
    readonly property string _warning:
    {
        //Re-evaluate when the detected list changes
        JavaRuntimeManager.runtimeListModel.count
        return _picksItself ? "" : JavaRuntimeManager.compatibilityWarning(_effectivePath, minecraftVersion)
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    //Emitted only for choices the user makes, not for syncing
    signal edited()

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function sync()
    {
        const index = runtimeCombo.indexOfValue(_effectivePath)
        runtimeCombo._activeValue = _effectivePath
        runtimeCombo.currentIndex = index

        //Paths from settings or metadata may not have been detected yet
        if(index < 0 && path.length > 0 && !JavaRuntimeManager.scanning)
            JavaRuntimeManager.addCustomRuntime(path)
    }

    function choose(newPath)
    {
        //Store the PATH default as empty so it follows the system
        path = newPath === "java" && !automatic ? "" : newPath
        _rejection = ""
        edited()
    }

    //-----------------------------------------------------------------------
    // Connections
    //-----------------------------------------------------------------------
    Connections
    {
        target: JavaRuntimeManager.runtimeListModel
        function onCountChanged() { root.sync() }
    }

    Connections
    {
        target: JavaRuntimeManager
        function onCustomRuntimeAdded(addedPath)
        {
            if(root._awaitingBrowse)
            {
                root._awaitingBrowse = false
                root.choose(addedPath)
            }
            root.sync()
        }
        function onCustomRuntimeRejected(rejectedPath, reason)
        {
            if(root._awaitingBrowse || rejectedPath === root.path) root._rejection = reason
            root._awaitingBrowse = false
        }
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    property bool _awaitingBrowse: false
    spacing: 4
    onPathChanged: sync()
    Component.onCompleted: sync()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    FileDialog
    {
        id: javaDialog
        title: qsTr("Choose a Java executable")
        fileMode: FileDialog.OpenFile
        nameFilters: Qt.platform.os === "windows" ? [qsTr("Java (java.exe javaw.exe)")] : []
        onAccepted:
        {
            root._awaitingBrowse = true
            JavaRuntimeManager.addCustomRuntime(selectedFile)
        }
    }

    StyledRowLayout /* Runtime Combo & Browse Button */
    {
        Layout.fillWidth: true

        StyledCombo
        {
            id: runtimeCombo
            objectName: "javaRuntimeCombo"
            Layout.fillWidth: true
            enabled: count > 0
            model: JavaRuntimeManager.runtimeListModel
            textRole: "label"
            valueRole: "path"
            onActivated: root.choose(currentValue)

            selectedDelegate: StyledText
            {
                text: runtimeCombo.currentText
                verticalAlignment: Text.AlignVCenter
            }

            delegate: StyledComboItem
            {
                required property string label
                required property string path
                required property int index
                text: label
                detail: path === "java" ? "" : path
                selected: runtimeCombo.currentIndex === index
            }

            StyledText /* Empty State */
            {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left
                anchors.leftMargin: runtimeCombo.leftPadding
                visible: runtimeCombo.currentIndex < 0
                color: root._picksItself ? ThemeManager.contrast : ThemeManager.contrastDull
                text: root._picksItself ? qsTr("Automatic")
                      : JavaRuntimeManager.scanning ? qsTr("Looking for Java…")
                      : root.path.length > 0 ? root.path
                      : qsTr("No Java found")
            }
        }

        IconButton
        {
            objectName: "javaAutomaticButton"
            visible: root.automatic && root.path.length > 0
            iconSource: "../../rsc/icons/undo.svg"
            toolTipText: qsTr("Choose automatically")
            onClicked: root.choose("")
        }

        StyledButton
        {
            text: qsTr("Browse…")
            secondary: true
            onClicked: javaDialog.open()
        }
    }

    StyledText /* Compatibility Warning */
    {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font: ThemeManager.captionFont
        color: root._rejection.length > 0 ? ThemeManager.bad : ThemeManager.warning
        text: root.issue
    }
}
