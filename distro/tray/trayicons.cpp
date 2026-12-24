#include "trayicons.h"

#include "trayfilter.h"

#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QFile>
#include <QImage>
#include <QPixmap>
#include <QRegularExpression>

#include <algorithm>
#include <cmath>

QIcon TrayIcons::toIcon(const QVariant &icon)
{
    if (icon.typeId() == QMetaType::QString) {
        const QString name = icon.toString();
        return name.startsWith(u'/') ? QIcon(name) : QIcon::fromTheme(name);
    }
    return icon.value<QIcon>();
}

TrayIcons::Ink TrayIcons::measure(const QIcon &icon)
{
    constexpr int side = 64;
    const QImage image = icon.pixmap(QSize(side, side), 1.0).toImage().convertToFormat(QImage::Format_ARGB32);
    int left = image.width(), top = image.height(), right = -1, bottom = -1;
    int darkest = 255, lightest = 0;
    bool grey = true;
    qreal painted = 0;
    for (int y = 0; y < image.height(); ++y) {
        const auto *line = reinterpret_cast<const QRgb *>(image.constScanLine(y));
        for (int x = 0; x < image.width(); ++x) {
            const int alpha = qAlpha(line[x]);
            painted += alpha / 255.0;
            if (alpha < 48) { // shadows and smoothing are not seen
                continue;
            }
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
            if (alpha > 200) {
                const auto [low, high] = std::minmax({qRed(line[x]), qGreen(line[x]), qBlue(line[x])});
                grey = grey && high - low < 12;
                darkest = std::min(darkest, low);
                lightest = std::max(lightest, high);
            }
        }
    }
    if (right < 0) {
        return {};
    }
    const qreal whole = std::max(image.width(), image.height());
    const QRectF bounds(left, top, right - left + 1, bottom - top + 1);
    return {
        .bounds = QRectF(bounds.x() / whole, bounds.y() / whole, bounds.width() / whole, bounds.height() / whole),
        .solidity = painted / (bounds.width() * bounds.height()),
        .plain = grey && lightest >= darkest && lightest - darkest < 24,
    };
}

qreal TrayIcons::balance(const Ink &ink)
{
    if (ink.bounds.isEmpty()) {
        return 1;
    }
    // An outline fills 4/5 of the side. A solid shape weighs more, and gets a bit less.
    const qreal solid = std::clamp((ink.solidity - 0.45) / 0.35, 0.0, 1.0);
    const qreal wanted = 0.80 - 0.05 * solid;
    const qreal width = ink.bounds.width();
    const qreal height = ink.bounds.height();
    // By area, so that a tall or a wide one is as big as the rest, but without leaving its place.
    const qreal scale = std::min(wanted / std::sqrt(width * height), 0.9 / std::max(width, height));
    return std::clamp(scale, 0.6, 1.5);
}

qreal TrayIcons::weight(const QString &id, const QVariant &icon)
{
    Ink ink = measure(toIcon(icon));
    if (ink.bounds.isEmpty()) {
        return 1;
    }
    Ink &seen = m_seen[id];
    if (!seen.bounds.isEmpty()) {
        ink.bounds = ink.bounds.united(seen.bounds);
        ink.solidity = std::max(ink.solidity, seen.solidity);
    }
    seen = ink;
    return balance(ink);
}

bool TrayIcons::plain(const QVariant &icon) const
{
    return measure(toIcon(icon)).plain;
}

bool TrayIcons::shownByDefault(const QString &itemId) const
{
    return TrayFilter::shownByDefault(itemId);
}

bool TrayIcons::isPinned(const QString &itemId, const QStringList &shown, const QStringList &hidden) const
{
    return TrayFilter::isPinned(itemId, shown, hidden);
}

QString TrayIcons::flatpakId(const QString &cgroup)
{
    static const QRegularExpression scope(QStringLiteral("/app-flatpak-(.+)-\\d+\\.scope"));
    return scope.match(cgroup).captured(1);
}

QVariant TrayIcons::resolve(const QVariant &icon, const QString &name, const QString &id, const QString &source)
{
    if (!measure(toIcon(icon)).bounds.isEmpty()) {
        return icon;
    }
    if (!name.isEmpty() && QIcon::hasThemeIcon(name)) {
        return name;
    }
    const QString key = id + u'\n' + source;
    if (const auto found = m_found.constFind(key); found != m_found.constEnd()) {
        return *found;
    }

    QStringList candidates;
    // `source` is its service on D-Bus followed by its path.
    const QString service = source.section(u'/', 0, 0);
    if (const auto *bus = QDBusConnection::sessionBus().interface(); bus && !service.isEmpty()) {
        if (const QDBusReply<uint> pid = bus->servicePid(service); pid.isValid()) {
            QFile cgroup(QStringLiteral("/proc/%1/cgroup").arg(pid.value()));
            if (cgroup.open(QIODevice::ReadOnly)) {
                candidates << flatpakId(QString::fromUtf8(cgroup.readAll()));
            }
        }
    }
    candidates << id << id.toLower() << name.section(u'_', 0, 0);
    const auto exists = std::ranges::find_if(candidates, [](const QString &candidate) {
        return !candidate.isEmpty() && QIcon::hasThemeIcon(candidate);
    });
    const QString found = exists == candidates.end() ? QStringLiteral("application-x-executable") : *exists;
    m_found.insert(key, found);
    return found;
}

#include "moc_trayicons.cpp"
