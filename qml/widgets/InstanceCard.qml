//---------------------------------------------------------------------------
// Filename: InstanceCard.qml
// Author: Charles Bassani
// Description: Widget for displaying a server or client on the home page
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Item
{
    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    implicitWidth: root.size
    implicitHeight: implicitWidth + 100

    Layout.preferredWidth: implicitWidth
    Layout.preferredHeight: implicitHeight

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    InstanceControls
    {
        id: controls
        instance: root.instance
    }

    HoverHandler
    {
        id: hoverHandler
    }

    MouseArea
    {
        id: mouseArea
        anchors.fill: parent
        onClicked: root.clicked(root.instance.id)
        cursorShape: Qt.PointingHandCursor
    }

    //-------------------------------------------------------------------
    // Content
    //-------------------------------------------------------------------
    ColumnLayout
    {
        anchors.fill: parent
        spacing: 0

        //-------------------------------------------------------------------
        // Icon
        //-------------------------------------------------------------------
        ServerIcon
        {
            id: icon
            implicitWidth: root.implicitWidth
            implicitHeight: root.implicitWidth
            source: root.instance.iconPath
            topLeftRadius: ThemeManager.innerRadiusPx
            topRightRadius: ThemeManager.innerRadiusPx
            radius: 0
            serverName: root.instance.name

            blur: root._showButton
            zoom: root._showButton

            //-------------------------------------------------------------------
            // Start/Stop Button
            //-------------------------------------------------------------------
            StartStopButton
            {
                startable: controls.startable
                stoppable: controls.stoppable

                anchors.centerIn: parent
                implicitWidth: ThemeManager.fieldHeightPx * 1.75
                implicitHeight: implicitWidth
                opacity: root._showButton ? 1.0 : 0.0

                onStart: controls.start()
                onStop: controls.stop()
            }

            StyledCheckBox
            {
                iconSource: "../../rsc/icons/star.svg"
                iconSize: 24
                backgroundColor: "transparent"
                backgroundColorHovered: "transparent"
                backgroundColorChecked: "transparent"

                borderWidth: 0

                iconColor: checked ? ThemeManager.warning
                           : hoverHandler.hovered ? ThemeManager.contrastDull : "transparent"
                iconColorHovered: iconColor

                anchors.top: parent.top
                anchors.right: parent.right
                anchors.margins: ThemeManager.contentSpacingPx

                checked: root.instance.favorited
                onClicked: controls.setFavorited(checked)
            }

            StyledProgressBar
            {
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                radius: 0
                visible: controls.preparing
                value: controls.client ? controls.client.progress : 0
            }
        }

        //-------------------------------------------------------------------
        // Info Content Background
        //-------------------------------------------------------------------
        Rectangle
        {
            Layout.fillHeight: true
            Layout.fillWidth: true
            bottomLeftRadius: ThemeManager.innerRadiusPx
            bottomRightRadius: ThemeManager.innerRadiusPx
            color: ThemeManager.surface2
            border.color: ThemeManager.surface3
            border.width: ThemeManager.borderWidthPx

            //-------------------------------------------------------------------
            // Info Content
            //-------------------------------------------------------------------
            StyledColumnLayout
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.contentSpacingPx * 2

                //-------------------------------------------------------------------
                // Name
                //-------------------------------------------------------------------
                StyledText
                {
                    font: ThemeManager.headingFont
                    text: root.instance.name
                    Layout.fillWidth: true
                }

                //-------------------------------------------------------------------
                // Version/Flavor + Status
                //-------------------------------------------------------------------
                StyledRowLayout
                {
                    Layout.fillWidth: true

                    //-------------------------------------------------------------------
                    // Version/Flavor Text
                    //-------------------------------------------------------------------
                    StyledText
                    {
                        //Installers can take minutes, so show what they're doing
                        text: controls.activity.length > 0 ? controls.activity
                                           : root.instance.flavorInfo.flavorString + " / " + root.instance.versionInfo.version
                        color: ThemeManager.contrastDull
                        Layout.alignment: Qt.AlignBottom
                        Layout.fillWidth: true
                    }

                    HorizontalSpacer {}

                    //-------------------------------------------------------------------
                    // Status
                    //-------------------------------------------------------------------
                    InstanceStatusPill
                    {
                        Layout.alignment: Qt.AlignRight
                        instance: root.instance
                    }
                }
            }
        }
    }

    //-------------------------------------------------------------------
    // Outline Overlay
    //-------------------------------------------------------------------
    Rectangle
    {
        anchors.fill: parent
        border.width:ThemeManager.borderWidthPx
        radius: ThemeManager.innerRadiusPx
        border.color: hoverHandler.hovered ? ThemeManager.primary0 : "transparent"
        color: "transparent"

        Behavior on border.color { ColorAnimation { duration: ThemeManager.transitionTime } }
    }

    //-----------------------------------------------------------------------
    // Signals
    //-----------------------------------------------------------------------
    signal clicked(string id)

    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property GameInstance instance
    required property int size

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _showButton: (hoverHandler.hovered && controls.startable) || controls.stoppable
}
