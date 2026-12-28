//---------------------------------------------------------------------------
// Filename: NotificationOverlay.qml
// Author: Charles Bassani
// Description: Floating bottom-right toast notifications that never shift UI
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
    id: root
    z: 1000

    ListView
    {
        id: toastList
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: 18
        width: Math.min(360, parent.width - 36)
        height: contentHeight
        interactive: false
        spacing: ThemeManager.contentSpacingPx
        verticalLayoutDirection: ListView.BottomToTop
        model: NotificationManager

        add: Transition
        {
            ParallelAnimation
            {
                StyledNumberAnimation { property: "opacity"; from: 0.0; to: 1.0 }
                StyledNumberAnimation { property: "x"; from: 24; to: 0 }
            }
        }

        remove: Transition
        {
            ParallelAnimation
            {
                StyledNumberAnimation { property: "opacity"; from: 1.0; to: 0.0 }
                StyledNumberAnimation { property: "x"; from: 0; to: 24 }
            }
        }

        displaced: Transition
        {
            StyledNumberAnimation { property: "y" }
        }

        delegate: Rectangle
        {
            id: toastCard
            required property int toastId
            required property string message
            required property string kind

            readonly property color accent: kind === "good" ? ThemeManager.good
                                            : kind === "bad" ? ThemeManager.bad
                                            : kind === "warning" ? ThemeManager.warning
                                            : ThemeManager.primary0
            readonly property string iconSource: kind === "good" ? "../../rsc/icons/check.svg"
                                                 : (kind === "bad" || kind === "warning") ? "../../rsc/icons/alert.svg"
                                                 : "../../rsc/icons/globe.svg"

            width: toastList.width
            implicitHeight: toastRow.implicitHeight + 20
            radius: ThemeManager.innerRadiusPx
            color: ThemeManager.surface2
            border.color: accent
            border.width: ThemeManager.borderWidthPx

            //Subtle tinted wash over surface2 so the toast stands out clearly
            Rectangle
            {
                anchors.fill: parent
                anchors.margins: ThemeManager.borderWidthPx
                radius: Math.max(0, parent.radius - ThemeManager.borderWidthPx)
                color: toastCard.kind === "good" ? ThemeManager.goodFill
                       : toastCard.kind === "bad" ? ThemeManager.badFill
                       : toastCard.kind === "warning" ? ThemeManager.warningFill
                       : ThemeManager.primaryFill
            }

            StyledRowLayout
            {
                id: toastRow
                anchors.fill: parent
                anchors.leftMargin: 14
                anchors.rightMargin: 10
                anchors.topMargin: 10
                anchors.bottomMargin: 10
                spacing: 10

                SvgIcon
                {
                    source: toastCard.iconSource
                    size: 16
                    color: toastCard.accent
                }

                StyledText
                {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    font: ThemeManager.bodyFont
                    text: toastCard.message
                    textFormat: Text.PlainText
                    color: ThemeManager.contrast
                }

                StyledButton
                {
                    implicitWidth: 24
                    implicitHeight: 24
                    radius: 8
                    secondary: true
                    backgroundColor: "transparent"
                    backgroundColorHovered: ThemeManager.surface3
                    borderColor: "transparent"
                    borderColorHovered: "transparent"
                    contentColor: ThemeManager.contrastDull
                    contentColorHovered: ThemeManager.contrast
                    iconSize: 12
                    iconSource: "../../rsc/icons/cross.svg"
                    onClicked: NotificationManager.dismiss(toastCard.toastId)
                }
            }
        }
    }
}
