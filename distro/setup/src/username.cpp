#include "username.h"

#include <QRegularExpression>

#include <pwd.h>

namespace UserName
{
Problem check(const QString &name)
{
    static const QRegularExpression start(QStringLiteral("^[a-z]"));
    static const QRegularExpression all(QStringLiteral("^[a-z0-9_-]+$"));
    if (name.isEmpty()) {
        return Problem::Empty;
    }
    if (name.size() > 32) {
        return Problem::TooLong;
    }
    if (!start.match(name).hasMatch()) {
        return Problem::BadStart;
    }
    if (!all.match(name).hasMatch()) {
        return Problem::BadCharacter;
    }
    // Also those that a service will create later, such as "tor", would be taken: only those that exist are known.
    return getpwnam(name.toLatin1().constData()) || name == u"root" ? Problem::Taken : Problem::None;
}

QString suggest(const QString &fullName)
{
    // Doing toUpper first turns some letters into others that are plain: ß → SS.
    QString name = fullName.trimmed().section(QRegularExpression(QStringLiteral("\\s+")), 0, 0).toUpper().toLower();
    name = name.normalized(QString::NormalizationForm_KD);
    name.remove(QRegularExpression(QStringLiteral("[^a-z0-9_-]")));
    name.remove(QRegularExpression(QStringLiteral("^[^a-z]+")));
    return name.left(32);
}

bool isHostName(const QString &name)
{
    static const QRegularExpression valid(QStringLiteral("^[A-Za-z0-9]([A-Za-z0-9-]{0,61}[A-Za-z0-9])?$"));
    return valid.match(name).hasMatch();
}
}
