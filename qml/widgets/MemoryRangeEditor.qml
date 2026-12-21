//---------------------------------------------------------------------------
// Filename: MemoryRangeEditor.qml
// Author: Charles Bassani
// Description: Edits a minimum and maximum Java heap size with presets,
//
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
    readonly property bool valid: xmsField.acceptableInput && xmxField.acceptableInput
                                  && Number(xmxField.text) >= Number(xmsField.text)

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
            model: [2048, 4096, 6144, 8192]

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
        to: Math.max(16384, Number(xmxField.text) || 4096)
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
                Layout.fillWidth: true
                placeholderText: "1024"
                validator: IntValidator { bottom: 1 }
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
                Layout.fillWidth: true
                placeholderText: "4096"
                validator: IntValidator { bottom: 1 }
                onTextChanged: if(!memSlider.second.pressed && acceptableInput) root._syncSliderFromFields()
            }
        }
    }
}
