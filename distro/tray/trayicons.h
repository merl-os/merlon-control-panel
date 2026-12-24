#pragma once

#include <QHash>
#include <QIcon>
#include <QObject>
#include <QRectF>
#include <QVariant>

/** Makes icons that come from everywhere look like a set. */
class TrayIcons : public QObject
{
    Q_OBJECT

public:
    /** What there is to see in an icon, in fractions of its side. */
    struct Ink {
        QRectF bounds;
        /** How much of those bounds is painted: a disc is almost 0.8, and an outline, half. */
        qreal solidity = 0;
        /** Of a single grey: it can be painted with the color of the text. */
        bool plain = false;
    };

    using QObject::QObject;

    /**
     * The icon that an application asked for or, if it cannot be found, its own.
     *
     * An application in a Flatpak may say that its icon is in a folder that only exists inside.
     */
    Q_INVOKABLE QVariant resolve(const QVariant &icon, const QString &name, const QString &id, const QString &source);

    /**
     * By how much to scale an icon so that it weighs as much as the others.
     *
     * An icon may change all the time, like a meter. What it has filled so far is remembered for
     * each `id`, because otherwise it would grow and shrink with it.
     */
    Q_INVOKABLE qreal weight(const QString &id, const QVariant &icon);
    /** Whether the color of the text can replace its own, which may not be seen on this taskbar. */
    Q_INVOKABLE bool plain(const QVariant &icon) const;

    /** The same as in TrayFilter, for the settings. */
    Q_INVOKABLE bool shownByDefault(const QString &itemId) const;
    Q_INVOKABLE bool isPinned(const QString &itemId, const QStringList &shown, const QStringList &hidden) const;

    static Ink measure(const QIcon &icon);
    static qreal balance(const Ink &ink);
    /** The application of a Flatpak from the control group of any of its processes. */
    static QString flatpakId(const QString &cgroup);

private:
    static QIcon toIcon(const QVariant &icon);

    QHash<QString, Ink> m_seen;
    QHash<QString, QString> m_found;
};
