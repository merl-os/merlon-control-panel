#pragma once

#include <QObject>
#include <QUrl>

/** Who is logged in and on which computer, for the sidebar and the home page. */
class SystemInfo : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString userName READ userName CONSTANT)
    Q_PROPERTY(QUrl avatar READ avatar CONSTANT)
    Q_PROPERTY(QString hostName READ hostName CONSTANT)
    Q_PROPERTY(QString osName READ osName CONSTANT)
    Q_PROPERTY(QString osLogo READ osLogo CONSTANT)
public:
    using QObject::QObject;

    QString userName() const;
    QUrl avatar() const;
    QString hostName() const;
    QString osName() const;
    QString osLogo() const;
};
