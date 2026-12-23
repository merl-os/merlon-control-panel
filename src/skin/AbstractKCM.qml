import QtQuick
import "original/kcmutils" as Original
import org.plasmacenter.skin

/**
 * KCMUtils' page for lists and grids, without its lines nor the darker backdrop it draws
 * behind them: in Windows 11 the whole page has the same background.
 */
Original.AbstractKCM {
    // The module's own code can see this id: it must not clash with the usual ones.
    id: skinnedPage

    Component.onCompleted: {
        SkinTools.hideSeparators(header);
        SkinTools.hideSeparators(footer);
        for (const child of contentItem.children) {
            if (child instanceof Rectangle && child.children.length === 0) {
                child.visible = false;
                break;
            }
        }
    }
}
