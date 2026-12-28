#include "places.h"

#include <KLocalizedString>
#include <QCollator>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QTimeZone>

#include <clocale>
#include <libintl.h>
#include <locale.h>

using namespace Qt::StringLiterals;

namespace Places
{
namespace
{
bool exists(const QString &name)
{
    const locale_t found = newlocale(LC_ALL_MASK, name.toLatin1().constData(), nullptr);
    if (found) {
        freelocale(found);
    }
    return found;
}

QString capital(const QString &name)
{
    return name.isEmpty() ? name : name.left(1).toUpper() + name.mid(1);
}

void sort(QList<Named> &all, const QLocale &locale)
{
    QCollator order(locale);
    order.setCaseSensitivity(Qt::CaseInsensitive);
    std::ranges::sort(all, [&order](const Named &a, const Named &b) {
        return order.compare(a.name, b.name) < 0;
    });
}

/** The first one that zone.tab gives for a country, which is that of most people there. */
QString mainZone(const QString &territory)
{
    QFile table(QStringLiteral("/usr/share/zoneinfo/zone.tab"));
    if (table.open(QIODevice::ReadOnly)) {
        while (!table.atEnd()) {
            const QList<QByteArray> fields = table.readLine().trimmed().split('\t');
            if (fields.size() >= 3 && fields[0] == territory.toLatin1()) {
                return QString::fromLatin1(fields[2]);
            }
        }
    }
    return {};
}
}

QList<Named> languages()
{
    QSet<QString> codes = KLocalizedString::availableDomainTranslations("plasmashell");
    codes.insert(QStringLiteral("en_US"));
    codes.remove(QStringLiteral("en"));
    codes.remove(QStringLiteral("x-test"));
    QList<Named> all;
    for (const QString &code : std::as_const(codes)) {
        const QLocale locale(code);
        if (locale.language() == QLocale::C) {
            continue;
        }
        // The only one that is called as its country even without saying which: "español de España".
        QString name = code == u"es" ? u"Español"_s : capital(locale.nativeLanguageName());
        // sr@latin, ca@valencia… Qt does not tell them apart.
        if (const QString kind = code.section(u'@', 1); !kind.isEmpty()) {
            name += u" ("_s + capital(kind) + u')';
        } else if (code.contains(u'_') && !name.contains(u'(') && !name.contains(u' ')) {
            name += u" ("_s + locale.nativeTerritoryName() + u')';
        }
        all.append({code, name});
    }
    sort(all, QLocale(QLocale::English));
    return all;
}

QString closestLanguage(const QString &locale, const QList<Named> &all)
{
    const QString whole = locale.section(u'.', 0, 0);
    for (const QString &code : {whole, whole.section(u'_', 0, 0)}) {
        if (std::ranges::any_of(all, [&code](const Named &one) {
                return one.id == code;
            })) {
            return code;
        }
    }
    return QStringLiteral("en_US");
}

QList<Named> territories(const QString &language)
{
    // Qt only knows the name of a country in English and in its own language: iso-codes has them in all of them.
    static const bool ready = bind_textdomain_codeset("iso_3166-1", "UTF-8") != nullptr;
    QFile file(QStringLiteral("/usr/share/iso-codes/json/iso_3166-1.json"));
    QHash<QString, QString> names;
    if (ready && file.open(QIODevice::ReadOnly)) {
        const QJsonArray countries = QJsonDocument::fromJson(file.readAll())[u"3166-1"_s].toArray();
        for (const QJsonValue &country : countries) {
            const QByteArray english = country[u"common_name"_s].toString(country[u"name"_s].toString()).toUtf8();
            names.insert(country[u"alpha_2"_s].toString(), QString::fromUtf8(dgettext("iso_3166-1", english.constData())));
        }
    }
    const QLocale spoken(language);
    QList<Named> all;
    for (int i = QLocale::AnyTerritory + 1; i <= QLocale::LastTerritory; ++i) {
        const auto territory = QLocale::Territory(i);
        const QString code = QLocale::territoryToCode(territory);
        // Those of a region, such as "419", have no zones.
        if (code.size() == 2 && !QTimeZone::availableTimeZoneIds(territory).isEmpty()) {
            all.append({code, names.value(code, QLocale::territoryToString(territory))});
        }
    }
    sort(all, spoken);
    return all;
}

QString territoryOf(const QString &language)
{
    return QLocale::territoryToCode(QLocale(language).territory());
}

QList<Named> timeZones(const QString &territory)
{
    const QString first = mainZone(territory);
    QList<Named> all;
    const auto ids = QTimeZone::availableTimeZoneIds(QLocale::codeToTerritory(territory));
    for (const QByteArray &id : ids) {
        const QString text = QString::fromLatin1(id);
        if (!text.contains(u'/') || text.startsWith(u"Etc/")) {
            continue;
        }
        const Named zone{text, text.section(u'/', -1).replace(u'_', u' ')};
        text == first ? all.prepend(zone) : all.append(zone);
    }
    return all;
}

QStringList locale(const QString &language, const QString &territory)
{
    const QString code = language.section(u'@', 0, 0).section(u'_', 0, 0);
    const QString both = code + u'_' + territory + u".UTF-8"_s;
    if (exists(both)) {
        return {u"LANG="_s + both};
    }
    QString own = QLocale(language).name() + u".UTF-8"_s;
    if (!exists(own)) {
        own = QStringLiteral("C.UTF-8");
    }
    QStringList all{u"LANG="_s + own};
    const auto spoken = QLocale::matchingLocales(QLocale::AnyLanguage, QLocale::AnyScript, QLocale::codeToTerritory(territory));
    for (const QLocale &one : spoken) {
        const QString formats = one.name() + u".UTF-8"_s;
        if (exists(formats)) {
            for (const char *kind : {"LC_TIME", "LC_NUMERIC", "LC_MONETARY", "LC_MEASUREMENT", "LC_PAPER", "LC_ADDRESS", "LC_TELEPHONE"}) {
                all.append(QString::fromLatin1(kind) + u'=' + formats);
            }
            break;
        }
    }
    return all;
}
}
