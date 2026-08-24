# Notes

## General
- **INITIALIZE YOUR FUCKING POINTERS**
- Structs with `Q_GADGET` for lists of data that change wholistically
- QObjects for data that has its own identity
- Make an `Item` in `Main.qml` and alias it to `mainContent` to allow rendereds to grab all the content. Access via `ApplicationWindow.window.mainContent`
- Use a `Loader` to null protect items
## AbstractListModel

Setup:
- `enum Roles { <1st Role Name> = Qt::UserRole + 1};`
- `int rowCount(const QModelIndex& arg_index = QModelIndex()) const override;`
- `QVariant data(const QModelIndex& arg_index, int arg_role) const override;`
- `QHash<int, QByteArray> roleNames() const override;`

Notes:
- Can either expose all variables within the models container items via roles or directly return the container as a `QVariant`
- Exposing container items directly require
    - `Q_DECLARE_META_TYPE` for the object
    - `QVariant::fromValue` to convert the object


## QSortFilterProxyModel
Setup:
- `bool filterAcceptsRow(int arg_sourceRow, const QModelIndex& arg_sourceParent) const override;`

Notes:
- Each filter requires a check in `filterAcceptsRow` function.
- `QModelIndex sourceIndex = sourceModel()->index(arg_sourceRow, 0, arg_sourceParent);` to get the source index
- `QVariant dataVar = sourceModel()->data(sourceIndex, <role>);` to get the data

## ListView
Notes:
- `clip` makes sure content doesn't over extend content area
- `displaced`, `add`, `remove` transitions on model changes

## Transitions
Notes:
- `SequentialAnimation` allows animations to be combined in sequence
- `PropertyAction` acts as a part of an animation setting a property
- `PauseAnimation` waits for a specific amount
- `NumberAnimation` changes a value or values from one to another

