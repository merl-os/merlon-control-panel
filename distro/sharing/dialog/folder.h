#pragma once

#include <QJsonObject>
#include <QObject>
#include <QQmlEngine>
#include <QVariantMap>

/** The folder of the window: what the service says about it, and what is asked to it. */
class Folder : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool loaded READ isLoaded NOTIFY changed)
    Q_PROPERTY(bool busy READ isBusy NOTIFY changed)
    /** The last thing that went wrong, or why it cannot be shared. */
    Q_PROPERTY(QString error READ error NOTIFY changed)
    Q_PROPERTY(QString refusal READ refusal NOTIFY changed)
    Q_PROPERTY(QString title READ title NOTIFY changed)
    Q_PROPERTY(QString path READ path NOTIFY changed)
    Q_PROPERTY(bool shared READ isShared NOTIFY changed)
    /** The one it has or, if it is not shared, the one it could have. */
    Q_PROPERTY(QString name READ name NOTIFY changed)
    /** What to write in the explorer of Windows, and in this one. */
    Q_PROPERTY(QString windowsAddress READ windowsAddress NOTIFY changed)
    Q_PROPERTY(QString address READ address NOTIFY changed)
    /** Account, "@group", or "*" → "read" or "write". */
    Q_PROPERTY(QVariantMap access READ access NOTIFY changed)
    /** name, fullName, me and state of everybody in this computer. */
    Q_PROPERTY(QVariantList people READ people NOTIFY changed)
    /** name and members of the groups of people. */
    Q_PROPERTY(QVariantList groups READ groups NOTIFY changed)
    /** id, empty until its router answers, name and allowed. */
    Q_PROPERTY(QVariantList networks READ networks NOTIFY changed)

public:
    explicit Folder(QObject *parent = nullptr);

    /** The linker leaves the module out of the programs that do not mention it. */
    static void registerTypes();
    static void open(const QString &path);
    static Folder *create(QQmlEngine *, QJSEngine *);

    bool isLoaded() const;
    bool isBusy() const;
    QString error() const;
    QString refusal() const;
    QString title() const;
    QString path() const;
    bool isShared() const;
    QString name() const;
    QString windowsAddress() const;
    QString address() const;
    QVariantMap access() const;
    QVariantList people() const;
    QVariantList groups() const;
    QVariantList networks() const;

    /** Why a name cannot be used, or nothing. */
    Q_INVOKABLE QString nameProblem(const QString &name) const;
    Q_INVOKABLE void share(const QString &name, const QVariantMap &access);
    Q_INVOKABLE void unshare();
    Q_INVOKABLE void allowNetwork(const QString &id, bool allowed);
    Q_INVOKABLE void copy(const QString &text) const;

    /** For the tests. */
    void setInfo(const QJsonObject &info);

Q_SIGNALS:
    void changed();
    /** It has just been shared, or what was chosen has been saved. */
    void saved();
    void removed();

private Q_SLOTS:
    void refresh();

private:
    void ask(const QString &method, const QVariantList &arguments, void (Folder::*done)());

    static QString s_path;
    QJsonObject m_info;
    QString m_error;
    bool m_busy = false;
};
