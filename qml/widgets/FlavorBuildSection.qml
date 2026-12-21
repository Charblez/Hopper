//---------------------------------------------------------------------------
// Filename: FlavorBuildSection.qml
// Author: Charles Bassani
// Description: Chooses a flavor's build or loader, open while the flavor
//              has any
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
ExpandableSection
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string label: ""
    property real labelWidth: 0

    //Empty leaves the choice to the installer
    readonly property string choice: secondaryCombo.currentIndex > 0 ? secondaryCombo.currentText : ""

    //-----------------------------------------------------------------------
    // Functions
    //-----------------------------------------------------------------------
    function selectLatest()
    {
        secondaryCombo.currentIndex = 0
    }

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    contentItem: StyledColumnLayout
    {
        anchors.left: parent.left
        anchors.right: parent.right

        StyledRowLayout /* Build/Loader Combo */
        {
            Layout.fillWidth: true

            StyledText
            {
                Layout.preferredWidth: root.labelWidth
                text: root.label
            }

            StyledCombo
            {
                id: secondaryCombo
                objectName: "newServerSecondaryCombo"
                Layout.fillWidth: true
                enabled: !VersionManifestManager.secondariesLoading
                model: [qsTr("Latest")].concat(VersionManifestManager.secondaries)

                selectedDelegate: StyledText
                {
                    verticalAlignment: Text.AlignVCenter
                    text: VersionManifestManager.secondariesLoading ? qsTr("Loading…") : secondaryCombo.currentText
                }

                delegate: StyledComboItem
                {
                    required property string modelData
                    required property int index
                    text: modelData
                    detail: index === 0 && VersionManifestManager.secondaries.length > 0
                            ? VersionManifestManager.secondaries[0] : ""
                    selected: secondaryCombo.currentIndex === index
                }
            }
        }

        StyledText /* Build/Loader Error */
        {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            font: ThemeManager.captionFont
            color: ThemeManager.warning
            text: VersionManifestManager.secondariesError.length > 0
                  ? qsTr("Couldn't load choices; the latest will be installed.") : ""
        }
    }
}
