//---------------------------------------------------------------------------
// Filename: MemoryRangeEditor.qml
// Author: Charles Bassani
// Description: Edits a minimum and maximum Java heap size with presets,
//              a slider and number fields kept in step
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
    property string namePrefix: ""    //Field objectNames are this plus MinRam and MaxRam
    property int smallestMb: 1
    readonly property string problem: !xmsField.acceptableInput || !xmxField.acceptableInput
                                      ? qsTr("Memory needs at least %1 MB for both.").arg(smallestMb)
                                      : !valid ? qsTr("Max memory must be at least the min.") : ""
    readonly property bool valid: xmsField.acceptableInput && xmxField.acceptableInput
                                  && Number(xmxField.text) >= Number(xmsField.text)

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property int _installedMb: JavaRuntimeManager.installedMemoryMb
    readonly property bool _overInstalled: _installedMb > 0 && Number(xmxField.text) > _installedMb

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias minimumText: xmsField.text
    property alias maximumText: xmxField.text

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function setRange(minimumMb, maximumMb)
    {
        xmsField.text = String(minimumMb)
        xmxField.text = String(maximumMb)
        _syncSliderFromFields()
    }

    function _syncSliderFromFields()
    {
        const minVal = Math.max(memSlider.from, Math.min(memSlider.to, Number(xmsField.text) || memSlider.from))
        const maxVal = Math.max(minVal, Math.min(memSlider.to, Number(xmxField.text) || minVal))
        memSlider.setValues(minVal, maxVal)
    }

    function _applyPreset(maxMb)
    {
        xmxField.text = String(maxMb)
        const curMin = Number(xmsField.text)
        if(!isFinite(curMin) || curMin <= 0 || curMin > maxMb)
            xmsField.text = String(Math.min(maxMb, Math.max(1024, Math.floor(maxMb / 2))))
        _syncSliderFromFields()
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledRowLayout
    {
        Layout.fillWidth: true

        StyledText
        {
            text: qsTr("Memory")
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull

            HoverHandler { id: memoryLabelHover }

            StyledToolTip
            {
                visible: memoryLabelHover.hovered
                text: qsTr("Java heap size (-Xms / -Xmx)")
            }
        }

        HorizontalSpacer {}

        Repeater
        {
            model: [2048, 4096, 6144, 8192].filter(mb => root._installedMb <= 0 || mb <= root._installedMb)

            StyledButton
            {
                required property int modelData
                readonly property bool selected: Number(xmxField.text) === modelData

                implicitWidth: 46
                implicitHeight: 26
                radius: 8
                secondary: true
                text: (modelData / 1024) + "G"
                backgroundColor: selected ? ThemeManager.primaryFill : ThemeManager.surface2
                backgroundColorHovered: selected ? ThemeManager.primaryFill : ThemeManager.surface3
                borderColor: selected ? ThemeManager.primary0 : ThemeManager.surface3
                contentColor: selected ? ThemeManager.primary1 : ThemeManager.contrast
                onClicked: root._applyPreset(modelData)
            }
        }
    }

    StyledRangeSlider
    {
        id: memSlider
        Layout.fillWidth: true
        from: 512
        //Ends at what this computer has, unless more is already typed in
        to: Math.max(root._installedMb > 0 ? Math.floor(root._installedMb / 512) * 512 : 16384,
                     Number(xmxField.text) || 0, 1024)
        stepSize: 512
        snapMode: RangeSlider.SnapAlways
        rangeColor: root.valid ? ThemeManager.primary0 : ThemeManager.bad
        firstToolTip: qsTr("Min: %1 MB").arg(Math.round(first.value))
        secondToolTip: qsTr("Max: %1 MB").arg(Math.round(second.value))

        first.onMoved: xmsField.text = String(Math.round(first.value))
        second.onMoved: xmxField.text = String(Math.round(second.value))
    }

    StyledRowLayout /* Min / Max MB Fields */
    {
        Layout.fillWidth: true
        spacing: ThemeManager.contentSpacingPx

        StyledColumnLayout
        {
            Layout.fillWidth: true
            spacing: 2
            StyledText { text: qsTr("Min (MB)"); font: ThemeManager.captionFont; color: ThemeManager.contrastDull }
            StyledTextField
            {
                id: xmsField
                objectName: root.namePrefix + "MinRam"
                Layout.fillWidth: true
                placeholderText: "1024"
                validator: IntValidator { bottom: root.smallestMb }
                onTextChanged: if(!memSlider.first.pressed && acceptableInput) root._syncSliderFromFields()
            }
        }

        StyledColumnLayout
        {
            Layout.fillWidth: true
            spacing: 2
            StyledText { text: qsTr("Max (MB)"); font: ThemeManager.captionFont; color: ThemeManager.contrastDull }
            StyledTextField
            {
                id: xmxField
                objectName: root.namePrefix + "MaxRam"
                Layout.fillWidth: true
                placeholderText: "4096"
                validator: IntValidator { bottom: root.smallestMb }
                onTextChanged: if(!memSlider.second.pressed && acceptableInput) root._syncSliderFromFields()
            }
        }
    }

    StyledText /* Problem or Warning */
    {
        Layout.fillWidth: true
        wrapMode: Text.WordWrap
        font: ThemeManager.captionFont
        color: root.problem.length > 0 ? ThemeManager.bad : ThemeManager.warning
        text: root.problem.length > 0 ? root.problem
              : root._overInstalled ? qsTr("More than the %1 GB in this computer.").arg((root._installedMb / 1024).toFixed(0)) : ""
    }
}
