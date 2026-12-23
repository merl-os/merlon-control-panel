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
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString osLogo READ osLogo CONSTANT)
    // Lists of maps with: label, value.
    Q_PROPERTY(QVariantList deviceSpecs READ deviceSpecs CONSTANT)
    Q_PROPERTY(QVariantList softwareSpecs READ softwareSpecs CONSTANT)
public:
    using QObject::QObject;

    QString userName() const;
    QUrl avatar() const;
    QString hostName() const;
    QString osName() const;
    QString osLogo() const;
    QVariantList deviceSpecs() const;
    QVariantList softwareSpecs() const;

    Q_INVOKABLE void copy(const QString &text) const;
};
