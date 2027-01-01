//---------------------------------------------------------------------------
// Filename: SignInPopup.qml
// Author: Charles Bassani
// Description: Signs in to Minecraft with a Microsoft account, or shows who
//              is signed in
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledPopup
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property QtObject account: AccountManager

    //-----------------------------------------------------------------------
    // Internal Properties
    //-----------------------------------------------------------------------
    readonly property bool _signedOut: account.state === AccountManager.SIGNED_OUT
    readonly property bool _waiting: account.state === AccountManager.WAITING_FOR_USER
    readonly property bool _busy: account.state === AccountManager.REQUESTING_CODE
                                  || account.state === AccountManager.SIGNING_IN

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    objectName: "signInPopup"
    width: 420
    padding: ThemeManager.contentSpacingPx * 2

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        spacing: ThemeManager.contentSpacingPx * 1.5

        StyledText
        {
            Layout.fillWidth: true
            text: root.account.signedIn ? qsTr("Minecraft account") : qsTr("Sign in to Minecraft")
            font: ThemeManager.headingFont
        }

        FeedbackBanner
        {
            objectName: "signInError"
            text: root.account.errorText
            kind: root.account.signedIn ? "warning" : "bad"
        }

        StyledText /* Not Set Up */
        {
            objectName: "signInUnavailable"
            Layout.fillWidth: true
            visible: root._signedOut && !root.account.available && root.account.errorText.length === 0
            text: qsTr("Sign-in isn't set up in this build of Hopper.")
            color: ThemeManager.contrastDull
            wrapMode: Text.WordWrap
        }

        StyledButton /* Sign In */
        {
            objectName: "signInButton"
            Layout.fillWidth: true
            visible: root._signedOut && root.account.available
            text: qsTr("Sign in with Microsoft")
            onClicked: root.account.signIn()
        }

        StyledRowLayout /* Test Player */
        {
            Layout.fillWidth: true
            visible: root._signedOut && root.account.developerAccountAvailable

            StyledTextField
            {
                id: testPlayerField
                objectName: "testPlayerField"
                Layout.fillWidth: true
                maximumLength: 16
                placeholderText: qsTr("Test player name")
                onAccepted: root.account.useDeveloperAccount(text)
            }

            StyledButton
            {
                objectName: "testPlayerButton"
                implicitWidth: 140
                secondary: true
                text: qsTr("Use test player")
                onClicked: root.account.useDeveloperAccount(testPlayerField.text)
            }
        }

        StyledText /* Code */
        {
            objectName: "signInCode"
            Layout.alignment: Qt.AlignHCenter
            visible: root._waiting
            text: root.account.userCode
            textFormat: Text.PlainText
            font: ThemeManager.titleFont
        }

        StyledButton
        {
            objectName: "signInOpenPageButton"
            Layout.fillWidth: true
            visible: root._waiting
            iconSource: "../../rsc/icons/externalLink.svg"
            iconSize: 15
            text: qsTr("Copy code and open page")
            onClicked: root.account.openVerificationPage()
        }

        Item /* Spinner */
        {
            objectName: "signInSpinner"
            Layout.alignment: Qt.AlignHCenter
            visible: root._busy
            implicitWidth: 28
            implicitHeight: 28

            SvgIcon
            {
                anchors.centerIn: parent
                size: 28
                source: "../../rsc/icons/refresh.svg"
                color: ThemeManager.contrastDull
            }

            RotationAnimation on rotation
            {
                running: root._busy && root.visible
                from: 0
                to: 360
                duration: 1100
                loops: Animation.Infinite
            }
        }

        StyledButton
        {
            objectName: "signInCancelButton"
            Layout.fillWidth: true
            visible: root._waiting || root._busy
            secondary: true
            text: qsTr("Cancel")
            onClicked: root.account.cancelSignIn()
        }

        StyledRowLayout /* Signed In */
        {
            Layout.fillWidth: true
            visible: root.account.signedIn
            spacing: ThemeManager.contentSpacingPx * 1.5

            PlayerHead
            {
                playerName: root.account.playerName
                skin: root.account.playerSkin
            }

            StyledText
            {
                objectName: "signInPlayerName"
                Layout.fillWidth: true
                text: root.account.playerName
                textFormat: Text.PlainText
                font: ThemeManager.subheadingFont
            }

            StyledButton
            {
                objectName: "signOutButton"
                secondary: true
                iconSource: "../../rsc/icons/logOut.svg"
                iconSize: 15
                text: qsTr("Sign out")
                onClicked: root.account.signOut()
            }
        }

        StyledText /* Required by Mojang's Usage Guidelines */
        {
            Layout.fillWidth: true
            text: qsTr("Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.")
            font: ThemeManager.captionFont
            color: ThemeManager.contrastDull
            wrapMode: Text.WordWrap
        }
    }
}
