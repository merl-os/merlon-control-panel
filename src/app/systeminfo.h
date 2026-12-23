#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>

/** Who is logged in and on which computer, for the sidebar, the home page and "About". */
class SystemInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString userName READ userName CONSTANT)
    Q_PROPERTY(QUrl avatar READ avatar CONSTANT)
    Q_PROPERTY(QString hostName READ hostName CONSTANT)
    Q_PROPERTY(QString model READ model CONSTANT)
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString osLogo READ osLogo CONSTANT)
    Q_PROPERTY(Network network READ network NOTIFY networkChanged)
    // Lists of maps with: label, value.
    Q_PROPERTY(QVariantList deviceSpecs READ deviceSpecs CONSTANT)
    Q_PROPERTY(QVariantList softwareSpecs READ softwareSpecs CONSTANT)
public:
    enum Network {
        UnknownNetwork, ///< nothing on this system can tell
        Offline,
        Online,
    };
    Q_ENUM(Network)

    explicit SystemInfo(QObject *parent = nullptr);

    QString userName() const;
    QUrl avatar() const;
    QString hostName() const;
    /** Empty in computers put together from parts whose vendors left it blank. */
    QString model() const;
    QString osName() const;
    QString osLogo() const;
    Network network() const;
    QVariantList deviceSpecs() const;
    QVariantList softwareSpecs() const;

    /** Picture of the desktop's wallpaper; empty if it is not a picture. */
    Q_INVOKABLE QUrl wallpaper(bool dark) const;
    Q_INVOKABLE void copy(const QString &text) const;

Q_SIGNALS:
    void networkChanged();
};
