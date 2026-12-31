#pragma once

#include <QObject>
#include <QStringList>
#include <QVariantList>

#include <functional>

/** Something on this computer that is updated with a tool of its own: the system, the apps... */
class UpdateSource : public QObject
{
    Q_OBJECT
public:
    struct Item {
        QString id;
        QString name;
        QString detail;
        QString icon; ///< from the icon theme
        QString glyph; ///< of ours, for what has no icon
        QStringList changes;
        bool operator==(const Item &) const = default;
    };

    using QObject::QObject;

    /** False if this computer does not use it at all. */
    virtual bool isAvailable() const = 0;
    /** Finds out what is known without asking the network. Ends with finished(). */
    virtual void load();
    /** Looks for updates. Ends with finished(). */
    virtual void check() = 0;
    /** Installs everything in items(). Ends with finished(). */
    virtual void install() = 0;
    /** Optional updates are only installed one by one, when somebody asks for that one. */
    virtual bool isOptional() const;
    /** Installs one of the optional ones. Ends with finished(). */
    virtual void installOne(const QString &id);
    /** Something is installed that will not be used until the computer restarts. */
    virtual bool isRestartPending() const;

    const QList<Item> &items() const;

Q_SIGNALS:
    /** @p error is empty if everything went well. */
    void finished(const QString &error);
    /** @p done goes from 0 to 1. @p item is the id of what is being installed, if it is known. */
    void progress(double done, const QString &step, const QString &item = {});

protected:
    using Line = std::function<void(const QString &)>;
    using Done = std::function<void(int exitCode, const QByteArray &output, const QString &error)>;
    /** Never blocks. @p done gets a negative exit code if the program did not even run. */
    void run(const QString &program, const QStringList &arguments, const Done &done, const Line &line = {});

    QList<Item> m_items;
};

/** Systems that are updated as a whole and used after restarting, such as Fedora Kinoite. */
class OstreeSource : public UpdateSource
{
    Q_OBJECT
public:
    struct Status {
        bool valid = false;
        bool busy = false; ///< the system is already changing something on its own
        bool restartPending = false;
        QList<Item> items;
        QVariantList versions; ///< maps with: version, installed (date), booted, pending
    };
    /** Reads what "rpm-ostree status --json" says. */
    static Status parse(const QByteArray &json);

    /** @p marker is a file that only exists in this kind of system. */
    explicit OstreeSource(const QString &marker = QStringLiteral("/run/ostree-booted"), QObject *parent = nullptr);

    bool isAvailable() const override;
    void load() override;
    void check() override;
    void install() override;
    bool isRestartPending() const override;
    QVariantList versions() const;

    /** Whether new versions are downloaded and left ready without asking. @param root is only for the tests */
    static bool isAutomatic(const QString &root = {});

private:
    void readStatus(const QString &earlierError);

    const QString m_marker;
    Status m_status;
};

class FlatpakSource : public UpdateSource
{
    Q_OBJECT
public:
    using UpdateSource::UpdateSource;

    bool isAvailable() const override;
    void check() override;
    void install() override;

private:
    void list(const QString &earlierError);
    /** Takes out what "flatpak update" would not install, given what "flatpak info" says of all of them. */
    static QList<QStringList> withoutInstalled(QList<QStringList> updates, const QByteArray &info);
    /** Each one with the columns that list() asks for. */
    void setUpdates(const QList<QStringList> &updates);
    /** Id of the item that a line of flatpak's output is about. */
    QString itemIn(const QString &line) const;

    /** Reference, as flatpak calls it, and the item where it is listed. */
    QList<std::pair<QString, QString>> m_references;
};

/** Of the computer and its devices, with fwupd. */
class FirmwareSource : public UpdateSource
{
    Q_OBJECT
public:
    using UpdateSource::UpdateSource;

    static QList<Item> parse(const QByteArray &json);

    bool isAvailable() const override;
    void check() override;
    void install() override;
    bool isOptional() const override;
    void installOne(const QString &id) override;
    bool isRestartPending() const override;

private:
    void list(const QString &earlierError);

    bool m_restartPending = false;
};
