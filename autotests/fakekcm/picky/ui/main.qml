import org.kde.kcmutils as KCMUtils
import org.kde.kirigami as Kirigami

KCMUtils.SimpleKCM {
    Kirigami.FormLayout {
        objectName: "originalFormLayout"
        // Undocumented property of the original that our FormLayout does not have.
        scrollablePage: null
    }
}
