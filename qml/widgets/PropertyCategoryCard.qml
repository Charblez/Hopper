//---------------------------------------------------------------------------
// Filename: PropertyCategoryCard.qml
// Author: Charles Bassani
// Description: Card with an editor row for each matching property of a category
//---------------------------------------------------------------------------
import Hopper 1.0
//---------------------------------------------------------------------------

import QtQuick

//---------------------------------------------------------------------------
// QML Definition
//---------------------------------------------------------------------------
DashboardCard
{
    //-----------------------------------------------------------------------
    // Properties
    //-----------------------------------------------------------------------
    required property ServerPropertiesModel propertiesModel
    required property string category
    property string filterText: ""

    //-----------------------------------------------------------------------
    // Property Setup
    //-----------------------------------------------------------------------
    id: root
    visible: categoryProxy.count > 0
    title: category

    //-----------------------------------------------------------------------
    // Component Setup
    //-----------------------------------------------------------------------
    ServerPropertiesFilterProxyModel
    {
        id: categoryProxy
        sourceModel: root.propertiesModel
        category: root.category
        filterText: root.filterText
        hiddenKeys: ["motd"]
    }

    Repeater /* One Row Per Property */
    {
        model: categoryProxy

        PropertyEditorRow
        {
            required property var model
            propertiesModel: root.propertiesModel
            key: model.key
            label: model.label
            tooltip: model.description.length > 0 ? model.description + "\n" + model.key : model.key
            type: model.type
            options: model.options
            minimum: model.minimum
            maximum: model.maximum
            value: model.value
            modified: model.modified
        }
    }
}
