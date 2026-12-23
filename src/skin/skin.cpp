#include "skin.h"

#include <QUrl>

#include <array>

using namespace Qt::StringLiterals;

namespace
{
constexpr auto s_kde = "/qt/qml/org/kde/"_L1;
constexpr auto s_skin = "/qt/qml/org/plasmacenter/skin/"_L1;
/** Folder from which our components import the ones they replace. */
constexpr auto s_original = "/qt/qml/org/plasmacenter/skin/original/"_L1;
constexpr auto s_originalMark = "original"_L1;

struct Replacement {
    QLatin1StringView original;
    QLatin1StringView ours;
};

constexpr std::array s_replacements{
    Replacement{"kirigami/layouts/FormLayout.qml"_L1, "FormLayout.qml"_L1},
    // Kirigami picks "cards" or "flat" depending on the environment.
    Replacement{"kirigami/forms/private/cards/Form.qml"_L1, "Form.qml"_L1},
    Replacement{"kirigami/forms/private/cards/FormGroup.qml"_L1, "FormGroup.qml"_L1},
    Replacement{"kirigami/forms/private/cards/FormEntry.qml"_L1, "FormEntry.qml"_L1},
    Replacement{"kirigami/forms/private/cards/FormSeparator.qml"_L1, "FormSeparator.qml"_L1},
    Replacement{"kirigami/forms/private/flat/Form.qml"_L1, "Form.qml"_L1},
    Replacement{"kirigami/forms/private/flat/FormGroup.qml"_L1, "FormGroup.qml"_L1},
    Replacement{"kirigami/forms/private/flat/FormEntry.qml"_L1, "FormEntry.qml"_L1},
    Replacement{"kirigami/forms/private/flat/FormSeparator.qml"_L1, "FormSeparator.qml"_L1},
    Replacement{"kirigami/controls/InlineViewHeader.qml"_L1, "InlineViewHeader.qml"_L1},
    Replacement{"kirigami/controls/ListSectionHeader.qml"_L1, "ListSectionHeader.qml"_L1},
    Replacement{"kirigami/styles/org.kde.desktop/AbstractApplicationHeader.qml"_L1, "AbstractApplicationHeader.qml"_L1},
    Replacement{"kcmutils/AbstractKCM.qml"_L1, "AbstractKCM.qml"_L1},
    Replacement{"kcmutils/ScrollView.qml"_L1, "ScrollView.qml"_L1},
    Replacement{"kcmutils/SimpleKCM.qml"_L1, "SimpleKCM.qml"_L1},
    Replacement{"desktop/ScrollBar.qml"_L1, "ScrollBar.qml"_L1},
    Replacement{"desktop/Slider.qml"_L1, "Slider.qml"_L1},
    Replacement{"desktop/private/CheckIndicator.qml"_L1, "CheckIndicator.qml"_L1},
    Replacement{"desktop/private/SwitchIndicator.qml"_L1, "SwitchIndicator.qml"_L1},
    Replacement{"desktop/private/DefaultListItemBackground.qml"_L1, "ListItemBackground.qml"_L1},
};
}

// Called from the thread that loads QML: it must not touch any state.
QUrl Skin::intercept(const QUrl &url, DataType type)
{
    // Components go through here twice, when their name is resolved and when they are
    // loaded. The query marks the originals, so that the second time they are let through.
    static const bool disabled = qEnvironmentVariableIsSet("PLASMACENTER_NO_SKIN");
    if (type != QmlFile || disabled || url.query() == s_originalMark) {
        return url;
    }
    const QString path = url.path();
    if (path.startsWith(s_original)) {
        QUrl original("qrc:"_L1 + s_kde + path.sliced(s_original.size()));
        original.setQuery(s_originalMark);
        return original;
    }
    // KDE's modules are read from resources or from disk, depending on the module.
    const qsizetype kde = path.indexOf("/qml/org/kde/"_L1);
    if (kde < 0) {
        return url;
    }
    const QStringView component = QStringView(path).sliced(kde + "/qml/org/kde/"_L1.size());
    for (const Replacement &replacement : s_replacements) {
        if (component == replacement.original) {
            return QUrl("qrc:"_L1 + s_skin + replacement.ours);
        }
    }
    return url;
}
