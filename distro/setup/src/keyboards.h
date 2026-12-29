#pragma once

#include <QList>
#include <QString>

/** The keyboards that the system knows. */
namespace Keyboards
{
struct Keyboard {
    QString layout;
    QString variant;
    /** In the language of the assistant. */
    QString name;
    QString id() const
    {
        return variant.isEmpty() ? layout : layout + u'/' + variant;
    }
};
/** Sorted by name. */
QList<Keyboard> all(const QString &file = QStringLiteral("/usr/share/X11/xkb/rules/base.xml"));
/** The usual one of a country: "ES" → "es", "MX" → "latam". It may not exist. */
QString usual(const QString &territory, const QString &language);
}
