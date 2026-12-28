#pragma once

#include <QList>
#include <QString>
#include <QStringList>

/** Languages, countries and time zones, and the locale that they make. */
namespace Places
{
struct Named {
    QString id;
    QString name;
};
/** Those that Plasma is translated into, each one with its own name. */
QList<Named> languages();
/** That of the system or, if there is none, the closest one to it. */
QString closestLanguage(const QString &locale, const QList<Named> &all);
/** The countries that have a time zone, in the language of the assistant. */
QList<Named> territories(const QString &language);
QString territoryOf(const QString &language);
/** The usual one of the country goes first. The name is that of the city. */
QList<Named> timeZones(const QString &territory);
/** What localectl is told: LANG and, if the language is not spoken there, the formats of the country. */
QStringList locale(const QString &language, const QString &territory);
}
