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
SettingsField
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property ServerPropertiesModel propertiesModel
    property string key
    property string type: "text"
    property var options: []
    property int minimum: -2147483648
    property int maximum: 2147483647
    property string value

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function edit(newValue)
    {
        if(newValue !== value) propertiesModel.setValue(key, newValue)
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "property_" + key

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    Loader
    {
        Layout.fillWidth: root.type !== "bool"
        sourceComponent: root.type === "bool" ? boolEditor
                         : root.type === "enum" ? enumEditor
                         : textEditor
    }

    HorizontalSpacer { visible: root.type === "bool" }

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
            placeholderText: root.type === "int" ? "0" : qsTr("Empty")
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
