import QtQuick
import "original/kcmutils" as Original

/** KCMUtils' list container, aligned with our cards. */
Original.ScrollView {
    // Not "root": KCMUtils' own code uses that name for the page this is in.
    id: skinnedScroll

    readonly property real __sideMargin: !framedView && width > 560 ? 18 : 0

    leftPadding: __sideMargin > 0 ? __sideMargin : background?.visible ? (background.leftPadding ?? 0) : 0
}
