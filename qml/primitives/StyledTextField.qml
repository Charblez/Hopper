//---------------------------------------------------------------------------
// Filename: StyledTextField.qml
// Author: Charles Bassani
// Description: Styled text field component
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
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string iconSourceFilled: "../../rsc/icons/cross.svg"
    property string iconSourceEmpty: "../../rsc/icons/cross.svg"
    property int transitionTime: ThemeManager.transitionTime

    property color backgroundColor: ThemeManager.surface2
    property color backgroundColorHovered: backgroundColor
    property color backgroundColorEditing: backgroundColor
    property color backgroundColorDisabled: backgroundColor

    property color borderColor: ThemeManager.surface3
    property color borderColorHovered: ThemeManager.primary0
    property color borderColorEditing: ThemeManager.primary0
    property color borderColorDisabled: backgroundColor

    property color textColor: ThemeManager.contrast
    property color textColorHovered: textColor
    property color textColorEditing: textColor
    property color textColorDisabled: textColor

    property color iconColor: ThemeManager.contrastDull
    property color iconColorHovered: ThemeManager.contrast
    property color iconColorFilled: iconColor
    property color iconColorDisabled: iconColor

    property color highlightedTextColor: ThemeManager.primary0
    property color placeholderTextColor: ThemeManager.contrastDull
    property color selectedTextColor: ThemeManager.contrast

    //-----------------------------------------------------------------------
    // Aliases
    //-----------------------------------------------------------------------
    property alias text: tf.text
    property alias placeholderText: tf.placeholderText
    property alias font: tf.font
    property alias iconSize: icon.size
    property alias validator: tf.validator
    property alias readOnly: tf.readOnly
    property alias cursorPosition: tf.cursorPosition
    property alias maximumLength: tf.maximumLength
    property alias echoMode: tf.echoMode
    readonly property bool acceptableInput: tf.acceptableInput
    readonly property bool editing: tf.activeFocus

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function insert(position, text)
    {
        tf.insert(position, text)
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal accepted()
    signal editingFinished()
    signal keyPressed(var event)

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    border.color: !root.enabled ? root.borderColorDisabled
                : tf.activeFocus ? root.borderColorEditing
                : hoverHandler.hovered ? root.borderColorHovered
                : root.borderColor
    color: !root.enabled ? root.backgroundColorDisabled
            : tf.activeFocus ? root.backgroundColorEditing
            : hoverHandler.hovered ? root.backgroundColorHovered
            : root.backgroundColor

    border.width: ThemeManager.borderWidthPx
    radius: ThemeManager.innerRadiusPx
    implicitHeight: ThemeManager.fieldHeightPx

    //Focusing the field from outside should start text entry
    onActiveFocusChanged: if(activeFocus) tf.forceActiveFocus()

    //-----------------------------------------------------------------------
    // Behaviors
    //-----------------------------------------------------------------------
    Behavior on color { StyledColorAnimation {} }
    Behavior on border.color { StyledColorAnimation {} }

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: hoverHandler }

    RowLayout
    {
        anchors.fill: parent
        spacing: 0

        TextField
        {
            id: tf

            Layout.fillWidth: true
            Layout.fillHeight: true

            font.family: ThemeManager.font
            font.pixelSize: 13
            font.weight: Font.DemiBold

            color: !root.enabled ? root.textColorDisabled
                    : tf.activeFocus ? root.textColorEditing
                    : hoverHandler.hovered ? root.textColorHovered
                    : root.textColor

            selectionColor: root.highlightedTextColor
            selectedTextColor: root.selectedTextColor
            placeholderTextColor: root.placeholderTextColor

            leftPadding: 12
            background: null

            Keys.onPressed: (event) => root.keyPressed(event)
            onAccepted: root.accepted()
            onEditingFinished: root.editingFinished()

            Behavior on color { StyledColorAnimation {} }
        }

        Button
        {
            id: clearButton

            Layout.preferredWidth: root.height
            Layout.fillHeight: true
            padding: 0
            background: null

            onClicked:
            {
                if(tf.text.length > 0 && !tf.readOnly)
                {
                    tf.clear()
                    root.editingFinished()
                    tf.forceActiveFocus()
                }
            }

            contentItem: SvgIcon
            {
                id: icon
                anchors.centerIn: parent
                source: tf.text !== "" ? root.iconSourceFilled : root.iconSourceEmpty
                color: !root.enabled ? root.iconColorDisabled
                       : clearButton.hovered ? root.iconColorHovered
                       : tf.text.length ? root.iconColorFilled
                       : root.iconColor
            }
        }
    }
}
