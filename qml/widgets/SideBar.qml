//---------------------------------------------------------------------------
// Filename: .qml
// Author: Charles Bassani
// Description:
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

    RowLayout
    {
        anchors.fill: parent
        anchors.topMargin: ThemeManager.contentSpacingPx
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.bottomMargin: ThemeManager.contentSpacingPx
        spacing: ThemeManager.contentSpacingPx

        ColumnLayout
        {
            Layout.fillWidth: true
            spacing: ThemeManager.contentSpacingPx

            ButtonGroup { id: sideBarButtonGroup }

            SideBarRadioButton
            {
                ButtonGroup.group: sideBarButtonGroup
                text: "Home"
                iconSource: "../../rsc/icons/home.svg"
                collapsed: _collapsed
                checked: true
                onCheckedChanged: if(checked) stackView.replace("../pages/HomePage.qml", StackView.Immediate)
            }

            SideBarRadioButton
            {
                ButtonGroup.group: sideBarButtonGroup
                text: "Settings"
                iconSource: "../../rsc/icons/settings.svg"
                collapsed: _collapsed
                onClicked: if(checked) stackView.replace("../pages/SettingsPage.qml", StackView.Immediate)
            }

            VerticalSpacer {}

            StyledCheckBox
            {
                id: collapseCB
                checked: true
                Layout.fillWidth: true
                implicitHeight: ThemeManager.fieldHeightPx
                iconSource: "../../rsc/icons/chevron.svg"
                radius: ThemeManager.innerRadiusPx / 2

                backgroundColor: ThemeManager.surface1
                backgroundColorChecked: ThemeManager.surface1
                backgroundColorHovered: ThemeManager.surface2

                borderColor: ThemeManager.surface1
                borderColorChecked: ThemeManager.surface1
                borderColorHovered: ThemeManager.surface3

                iconColor: ThemeManager.contrastDull
                iconColorHovered: ThemeManager.contrast
                iconColorChecked: ThemeManager.contrastDull

                iconRotation: checked ? 180 : 0
            }
        }


        Rectangle
        {
            width: 2
            color: ThemeManager.surface2
            Layout.fillHeight: true
        }
    }

    color: ThemeManager.surface1

    Layout.fillHeight: true

    implicitWidth: _collapsed ? 75 : 200

    Behavior on implicitWidth
    {
        NumberAnimation
        {
            duration: ThemeManager.transitionTime
            easing.type: Easing.OutCubic
        }
    }

    required property StackView stackView
    readonly property bool _collapsed: !collapseCB.checked
}
