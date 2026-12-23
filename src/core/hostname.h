#pragma once

#include <QDBusConnection>
#include <QDBusMessage>
#include <QObject>

/** The name of the computer on the network. It is systemd-hostnamed that changes it. */
class HostName : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name NOTIFY nameChanged)
    /** False until it is known, and where nothing can do it. */
    Q_PROPERTY(bool canRename READ canRename NOTIFY canRenameChanged)
    /** Waiting for the password or for the change itself. */
    Q_PROPERTY(bool busy READ isBusy NOTIFY busyChanged)
public:
    explicit HostName(const QDBusConnection &bus = QDBusConnection::systemBus(), QObject *parent = nullptr);

    QString name() const;
    bool canRename() const;
    bool isBusy() const;

    /** Whether a computer can be called like that. */
    Q_INVOKABLE static bool isValid(const QString &name);
    /** Plasma asks for an administrator's password. It ends with finished(). */
    Q_INVOKABLE void rename(const QString &name);

Q_SIGNALS:
    void nameChanged();
    void canRenameChanged();
    void busyChanged();
    /** Without an error, the computer already has its new name. */
    void finished(const QString &error);

private Q_SLOTS:
    void propertiesChanged(const QString &interface, const QVariantMap &changed);

private:
    void setName(const QString &name);
    void setBusy(bool busy);
    void clearPrettyName();

    QDBusConnection m_bus;
    QString m_name;
    bool m_canRename = false;
    bool m_busy = false;
};
