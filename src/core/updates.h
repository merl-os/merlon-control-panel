#pragma once

#include "updatesource.h"

#include <QDateTime>
#include <QEventLoopLocker>

#include <memory>
#include <optional>
#include <vector>

/** All that can be updated on this computer, as a single list, for the "Software update" page. */
class Updates : public QObject
{
    Q_OBJECT
    Q_PROPERTY(State state READ state NOTIFY changed)
    /** Maps with: id, name, detail, icon, glyph, changes (list of texts), current (being installed). */
    Q_PROPERTY(QVariantList items READ items NOTIFY changed)
    /** The same, for those that are only installed one by one. */
    Q_PROPERTY(QVariantList optionalItems READ optionalItems NOTIFY changed)
    /** Of the system, newest first. See OstreeSource::Status. */
    Q_PROPERTY(QVariantList versions READ versions NOTIFY changed)
    Q_PROPERTY(bool restartPending READ isRestartPending NOTIFY changed)
    /** False if the applications are updated by another one, the store. */
    Q_PROPERTY(bool includesApps READ includesApps CONSTANT)
    /** False if the system's own packages are updated by another application. */
    Q_PROPERTY(bool includesSystem READ includesSystem CONSTANT)
    Q_PROPERTY(QString error READ error NOTIFY changed)
    /** Empty if it was never checked. */
    Q_PROPERTY(QString lastCheck READ lastCheck NOTIFY changed)
    /** From 0 to 1, or negative if it is not known. */
    Q_PROPERTY(double progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(QString step READ step NOTIFY progressChanged)
public:
    enum State {
        Unknown, ///< not checked yet
        Checking,
        Installing,
        Available,
        UpToDate,
        Failed, ///< and nothing to install; see error
    };
    Q_ENUM(State)

    /** @param withApps is false where the store updates the Flatpak applications */
    explicit Updates(bool withApps = true, QObject *parent = nullptr);
    /** With other sources, for the tests. The system's one has to be there too if it is used. */
    explicit Updates(std::vector<std::unique_ptr<UpdateSource>> sources, QObject *parent = nullptr);

    State state() const;
    QVariantList items() const;
    QVariantList optionalItems() const;
    QVariantList versions() const;
    bool isRestartPending() const;
    bool includesApps() const;
    bool includesSystem() const;
    QString error() const;
    QString lastCheck() const;
    double progress() const;
    QString step() const;

    /** Only what is known without asking the network. */
    Q_INVOKABLE void load();
    Q_INVOKABLE void check();
    /** The first time it is called, the same as check(). */
    Q_INVOKABLE void checkOnce();
    /** All but the optional ones. It goes on if the window is closed. */
    Q_INVOKABLE void install();
    /** One of the optional ones, by its id. */
    Q_INVOKABLE void installOptional(const QString &id);
    /** Plasma asks first. */
    Q_INVOKABLE void restart() const;
    /** Discover, for the packages of the systems that are not an image. */
    Q_INVOKABLE void openDiscover() const;

Q_SIGNALS:
    void changed();
    void progressChanged();
    /** Whatever was being installed has ended; see error. */
    void installed();

private:
    void ask(void (UpdateSource::*question)());
    void sourceFinished(UpdateSource *source, const QString &error);
    void setProgress(double done, const QString &step);
    bool isBusy() const;
    void startInstalling(const QList<UpdateSource *> &queue);
    QVariantList list(bool optional) const;

    std::vector<std::unique_ptr<UpdateSource>> m_sources;
    State m_state = Unknown;
    bool m_loading = false;
    bool m_checked = false;
    int m_waiting = 0; ///< sources that have not answered yet
    QList<UpdateSource *> m_queue; ///< to install from; the first one is at it
    qsizetype m_queued = 0;
    QStringList m_errors;
    QString m_current;
    double m_progress = 0;
    QString m_step;
    std::optional<QEventLoopLocker> m_keepRunning;
};
