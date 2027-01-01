//---------------------------------------------------------------------------
// Filename: AccountButton.qml
// Author: Charles Bassani
// Description: Side bar button showing who is signed in, which opens the
//              sign-in popup
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
Button
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property bool collapsed: false

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "accountButton"
    hoverEnabled: true
    implicitHeight: ThemeManager.fieldHeightPx
    Layout.fillWidth: true
    text: AccountManager.signedIn ? AccountManager.playerName : qsTr("Sign in")
    contentItem: null
    onClicked: signInPopup.open()

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    background: Rectangle
    {
        radius: ThemeManager.innerRadiusPx / 2
        color: root.hovered ? ThemeManager.surface2 : ThemeManager.surface1
        border.color: root.hovered ? ThemeManager.surface3 : ThemeManager.surface1
        border.width: ThemeManager.borderWidthPx

        Behavior on color { StyledColorAnimation {} }
        Behavior on border.color { StyledColorAnimation {} }
    }

    Item /* Head or Icon */
    {
        id: picture
        width: 22
        height: 22
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: parent.left
        anchors.leftMargin: root.collapsed ? (parent.width - width) / 2 : ThemeManager.contentSpacingPx

        PlayerHead
        {
            anchors.fill: parent
            visible: AccountManager.signedIn
            playerName: AccountManager.playerName
            skin: AccountManager.playerSkin
        }

        SvgIcon
        {
            anchors.centerIn: parent
            visible: !AccountManager.signedIn
            source: "../../rsc/icons/user.svg"
            color: root.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
        }

        Behavior on anchors.leftMargin { StyledNumberAnimation {} }
    }

    StyledText
    {
        text: root.text
        textFormat: Text.PlainText
        opacity: root.collapsed ? 0.0 : 1.0
        anchors.verticalCenter: parent.verticalCenter
        anchors.left: picture.right
        anchors.leftMargin: ThemeManager.contentSpacingPx
        anchors.right: parent.right
        anchors.rightMargin: ThemeManager.contentSpacingPx
        color: root.hovered ? ThemeManager.contrast : ThemeManager.contrastDull
    }

    StyledToolTip
    {
        visible: root.collapsed && root.hovered
        text: root.text
    }

    SignInPopup { id: signInPopup }
}
