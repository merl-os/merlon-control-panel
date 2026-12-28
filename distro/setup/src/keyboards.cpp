#include "keyboards.h"

#include <QCollator>
#include <QFile>
#include <QXmlStreamReader>

#include <libintl.h>

namespace Keyboards
{
namespace
{
QString translated(const QString &name)
{
    // That of xkeyboard-config, which is not ours nor of KDE.
    static const bool ready = bind_textdomain_codeset("xkeyboard-config", "UTF-8") != nullptr;
    return ready ? QString::fromUtf8(dgettext("xkeyboard-config", name.toUtf8().constData())) : name;
}
}

QList<Keyboard> all(const QString &file)
{
    QFile rules(file);
    if (!rules.open(QIODevice::ReadOnly)) {
        return {};
    }
    QList<Keyboard> found;
    QString layout, name, description;
    bool inVariants = false, inLayouts = false;
    QXmlStreamReader xml(&rules);
    while (!xml.atEnd()) {
        xml.readNext();
        const auto tag = xml.name();
        if (xml.isStartElement()) {
            if (tag == u"layoutList") {
                inLayouts = true;
            } else if (tag == u"variantList") {
                inVariants = true;
            } else if (inLayouts && tag == u"configItem") {
                name.clear();
                description.clear();
            } else if (inLayouts && tag == u"name") {
                name = xml.readElementText();
            } else if (inLayouts && tag == u"description") {
                description = xml.readElementText();
            }
        } else if (xml.isEndElement()) {
            if (tag == u"layoutList") {
                break;
            } else if (tag == u"variantList") {
                inVariants = false;
            } else if (inLayouts && tag == u"configItem") {
                if (!inVariants) {
                    layout = name;
                }
                if (layout != u"custom") {
                    found.append({layout, inVariants ? name : QString(), translated(description)});
                }
            }
        }
    }
    QCollator order;
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::stable_sort(found, [&order](const Keyboard &a, const Keyboard &b) {
        return order.compare(a.name, b.name) < 0;
    });
    return found;
}

QString usual(const QString &territory, const QString &language)
{
    static const QStringList latin{
        QStringLiteral("AR"), QStringLiteral("BO"), QStringLiteral("CL"), QStringLiteral("CO"), QStringLiteral("CR"),
        QStringLiteral("CU"), QStringLiteral("DO"), QStringLiteral("EC"), QStringLiteral("GT"), QStringLiteral("HN"),
        QStringLiteral("MX"), QStringLiteral("NI"), QStringLiteral("PA"), QStringLiteral("PE"), QStringLiteral("PR"),
        QStringLiteral("PY"), QStringLiteral("SV"), QStringLiteral("UY"), QStringLiteral("VE"),
    };
    if (language == u"es" && latin.contains(territory)) {
        return QStringLiteral("latam");
    }
    if (territory == u"CA") {
        return language == u"fr" ? QStringLiteral("ca") : QStringLiteral("us");
    }
    return territory.toLower();
}
}
