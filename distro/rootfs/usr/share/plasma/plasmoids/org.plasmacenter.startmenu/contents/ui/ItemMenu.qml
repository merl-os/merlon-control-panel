import QtQuick
import org.kde.plasma.extras as PlasmaExtras

/** Context menu of anything that can be opened: to pin it, and the actions that Plasma offers. */
QtObject {
    id: root

    required property var favorites
    signal done

    property var shown: null

    readonly property Component menuComponent: Component {
        PlasmaExtras.Menu {}
    }
    readonly property Component itemComponent: Component {
        PlasmaExtras.MenuItem {}
    }

    function show(item: Item, position: point, model: var, row: int, entry: var): void {
        shown?.destroy();
        const menu = menuComponent.createObject(item, {
            visualParent: item
        });
        shown = menu;
        const add = (text, icon, action) => {
            const menuItem = itemComponent.createObject(menu, {
                text,
                icon
            });
            menuItem.clicked.connect(action);
            menu.addMenuItem(menuItem);
        };

        const id = entry.favoriteId ?? "";
        if (id.length > 0 && favorites) {
            if (favorites.isFavorite(id)) {
                add(i18nc("@action:inmenu", "Unpin from Start"), "window-unpin", () => favorites.removeFavorite(id));
            } else {
                add(i18nc("@action:inmenu", "Pin to Start"), "window-pin", () => favorites.addFavorite(id));
            }
        }
        for (const action of entry.actionList ?? []) {
            if (action.type === "separator") {
                menu.addMenuItem(itemComponent.createObject(menu, {
                    separator: true
                }));
            } else if (action.type === "title" || action.subActions) {
                continue; // no submenus: only what can be done with one click
            } else {
                add(action.text, action.icon ?? "", () => {
                    if (model.trigger(row, action.actionId, action.actionArgument)) {
                        root.done();
                    }
                });
            }
        }
        menu.open(position.x, position.y);
    }
}
