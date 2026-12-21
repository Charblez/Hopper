//---------------------------------------------------------------------------
// Filename: SettingsField.qml
// Author: Charles Bassani
// Description: Labelled row holding the controls of one setting
//---------------------------------------------------------------------------
import Hopper 1.0
import QtQuick
import QtQuick.Layouts

RowLayout {
    id: root
    property string label
    property string description
    property string tooltip     // Shown when hovering the label
    property bool modified: false
    default property alias editor: editorRow.data
    Layout.fillWidth: true
    spacing: 16
    data: [ColumnLayout {
        Layout.preferredWidth: 220
        Layout.maximumWidth: 220
        HoverHandler { id: labelHover; enabled: root.tooltip.length > 0 }
        StyledToolTip {
            visible: labelHover.hovered && root.tooltip.length > 0
            text: root.tooltip
        }
        StyledText {
            text: root.label
            color: root.modified ? ThemeManager.primary0 : ThemeManager.contrast
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
        StyledText {
            text: root.description
            visible: text.length > 0
            color: ThemeManager.contrastDull
            font: ThemeManager.captionFont
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
        }
    },
    RowLayout { id: editorRow; Layout.fillWidth: true }]
}
