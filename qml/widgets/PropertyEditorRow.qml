//---------------------------------------------------------------------------
// Filename: PropertyEditorRow.qml
// Author: Charles Bassani
// Description: Edits one server.properties value with a control fitting
//              its type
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
StyledRowLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property ServerPropertiesModel propertiesModel
    property string key
    property string label
    property string tooltip     //Shown when hovering the label
    property string type: "text"
    property var options: []
    property int minimum: -2147483648
    property int maximum: 2147483647
    property string value
    property bool modified: false

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _isBool: type === "bool"

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function edit(newValue)
    {
        if(newValue !== value) propertiesModel.setValue(key, newValue)
    }

    function revert()
    {
        if(propertiesModel) propertiesModel.revertKey(key)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "property_" + key
    readonly property int _labelWidth: root.parent ? Math.round(root.parent.width / 3) : 220
    Layout.fillWidth: true
    spacing: ThemeManager.contentSpacingPx * 1.5

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    HoverHandler { id: rowHover }

    StyledRowLayout /* Label & Modified Dot */
    {
        //Booleans are compact: label takes the slack, switch sits right
        Layout.fillWidth: root._isBool
        //Labels get about a third of the row and wrap instead of eliding
        //Sized from the parent column, not this row, so the layout can't feed back into itself
        Layout.preferredWidth: root._isBool ? -1 : root._labelWidth
        Layout.maximumWidth: root._isBool ? Number.POSITIVE_INFINITY : root._labelWidth
        spacing: ThemeManager.contentSpacingPx * 0.75

        HoverHandler { id: labelHover; enabled: root.tooltip.length > 0 }

        StyledToolTip
        {
            visible: labelHover.hovered && root.tooltip.length > 0
            text: root.tooltip
        }

        StyledText /* Label */
        {
            Layout.fillWidth: true
            Layout.maximumWidth: implicitWidth
            text: root.label
            wrapMode: Text.WordWrap
            elide: Text.ElideNone
        }

        Rectangle /* Modified Dot */
        {
            implicitWidth: 6
            implicitHeight: 6
            radius: 3
            color: ThemeManager.primary0
            visible: root.modified
        }

        Item { Layout.fillWidth: true }
    }

    Loader
    {
        Layout.fillWidth: !root._isBool
        sourceComponent: root._isBool ? boolEditor
                         : root.type === "enum" ? enumEditor
                         : textEditor
    }

    StyledButton /* Reset This Key */
    {
        //Keeps its space so rows don't shift as edits come and go
        implicitWidth: ThemeManager.fieldHeightPx
        implicitHeight: ThemeManager.fieldHeightPx
        secondary: true
        backgroundColor: "transparent"
        backgroundColorHovered: ThemeManager.surface2
        borderColor: "transparent"
        backgroundColorDisabled: "transparent"
        iconSource: "../../rsc/icons/undo.svg"
        iconSize: 14
        enabled: root.modified
        opacity: !root.modified ? 0.0 : rowHover.hovered ? 1.0 : 0.6
        onClicked: root.revert()

        Behavior on opacity { StyledNumberAnimation {} }

        StyledToolTip
        {
            visible: parent.hovered && root.modified
            text: qsTr("Reset to saved value")
        }
    }

    Component
    {
        id: boolEditor

        StyledCheckBox
        {
            //Re-applied after toggles so reverts show up
            checked: root.value === "true"
            onToggled: root.edit(checked ? "true" : "false")
            Connections
            {
                target: root
                function onValueChanged() { checked = root.value === "true" }
            }
        }
    }

    Component
    {
        id: enumEditor

        StyledCombo
        {
            id: combo

            //Keep values the schema doesn't know about selectable
            model: root.options.indexOf(root.value) >= 0 || root.value.length === 0
                   ? root.options : [root.value].concat(root.options)
            currentIndex: model.indexOf(root.value)
            onActivated: root.edit(currentText)

            selectedDelegate: StyledText
            {
                text: combo.currentText
                verticalAlignment: Text.AlignVCenter
            }

            delegate: StyledComboItem
            {
                required property string modelData
                required property int index
                text: modelData
                selected: combo.currentIndex === index
            }
        }
    }

    Component
    {
        id: textEditor

        StyledTextField
        {
            id: field
            text: root.value
            placeholderText: root.type === "int" ? "0" : ""
            validator: root.type === "int" ? intValidator : null

            onTextChanged: if(acceptableInput) root.edit(text)
            onEditingFinished: if(!acceptableInput) text = root.value

            IntValidator
            {
                id: intValidator
                bottom: root.minimum
                top: root.maximum
            }

            Connections
            {
                target: root
                function onValueChanged() { if(field.text !== root.value) field.text = root.value }
            }
        }
    }
}
