//---------------------------------------------------------------------------
// Filename: FlavorBuildSection.qml
// Author: Charles Bassani
// Description: Chooses a flavor's build or loader
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick
import QtQuick.Layouts

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
StyledColumnLayout
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    property string label: ""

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
    spacing: 4

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    StyledText
    {
        text: root.label
        font: ThemeManager.captionFont
        color: ThemeManager.contrastDull
    }

    StyledCombo
    {
        id: secondaryCombo
        objectName: "newInstanceSecondaryCombo"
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
