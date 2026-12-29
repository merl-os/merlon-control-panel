#pragma once

#include "keyboards.h"
#include "places.h"

#include <QJsonObject>
#include <QObject>
#include <QProcess>
#include <QUrl>
#include <QVariant>
#include <qqmlintegration.h>

class QJSEngine;
class QQmlEngine;

/**
 * What is being chosen, and what is done with it in the end.
 *
 * Until apply() nothing of the computer changes, except what has to be seen or used at once: the language, the keyboard,
 * the network and the look, all of them only in the session of the assistant.
 */
class Setup : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    // The lists: {id, name} each.
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)
    Q_PROPERTY(QVariantList territories READ territories NOTIFY languageChanged)
    Q_PROPERTY(QVariantList timeZones READ timeZones NOTIFY territoryChanged)
    Q_PROPERTY(QVariantList keyboards READ keyboards NOTIFY languageChanged)
    Q_PROPERTY(QList<QUrl> avatars READ avatars CONSTANT)
    /** {id, name, light, dark}, with small pictures. */
    Q_PROPERTY(QVariantList wallpapers READ wallpapers CONSTANT)

    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)
    Q_PROPERTY(QString territory READ territory WRITE setTerritory NOTIFY territoryChanged)
    Q_PROPERTY(QString timeZone MEMBER m_timeZone NOTIFY timeZoneChanged)
    Q_PROPERTY(QString keyboard READ keyboard WRITE setKeyboard NOTIFY keyboardChanged)
    Q_PROPERTY(QString hostName MEMBER m_hostName NOTIFY hostNameChanged)
    Q_PROPERTY(QString fullName MEMBER m_fullName NOTIFY accountChanged)
    Q_PROPERTY(QString userName MEMBER m_userName NOTIFY accountChanged)
    Q_PROPERTY(QString password MEMBER m_password NOTIFY accountChanged)
    Q_PROPERTY(QUrl avatar MEMBER m_avatar NOTIFY avatarChanged)
    Q_PROPERTY(bool dark READ dark WRITE setDark NOTIFY lookChanged)
    /** Without one, that of the theme. */
    Q_PROPERTY(QString accent READ accent WRITE setAccent NOTIFY lookChanged)
    Q_PROPERTY(QString wallpaper MEMBER m_wallpaper NOTIFY lookChanged)
    /** Of the screen, in hundredths: 100, 125… or 0 if it cannot be changed. */
    Q_PROPERTY(int scale READ scale WRITE setScale NOTIFY scaleChanged)

    /** The choices of Security, as in its own assistant: dns, vpn, firewall, audit and sensor. */
    Q_PROPERTY(QVariantMap protection MEMBER m_protection NOTIFY protectionChanged)
    /** Whether Security is installed, and what it needs for two of them. */
    Q_PROPERTY(bool protects READ protects CONSTANT)
    Q_PROPERTY(bool hasFirewall READ hasFirewall CONSTANT)
    Q_PROPERTY(bool hasWarp READ hasWarp CONSTANT)
    /** What already protects the computer without choosing anything: system, kernel, dumps, wifi, clipboard and updates. */
    Q_PROPERTY(QStringList builtIn READ builtIn CONSTANT)

    /** "" while choosing; then "working", "done" or "failed". */
    Q_PROPERTY(QString state READ state NOTIFY stateChanged)
    /** What is being done now, and what could not be done although the account is ready. */
    Q_PROPERTY(QString step READ step NOTIFY stateChanged)
    Q_PROPERTY(QStringList skipped READ skipped NOTIFY stateChanged)
    /** The protections that already work: dns, vpn, firewall, audit and sensor. */
    Q_PROPERTY(QStringList turnedOn READ turnedOn NOTIFY stateChanged)
    Q_PROPERTY(QString error READ error NOTIFY stateChanged)

public:
    /** With a parent, or QML would make one of its own instead of asking create(). */
    explicit Setup(QObject *parent);
    ~Setup() override;
    static Setup *create(QQmlEngine *, QJSEngine *);
    static Setup *instance();

    QVariantList languages() const;
    QVariantList territories() const;
    QVariantList timeZones() const;
    QVariantList keyboards() const;
    QList<QUrl> avatars() const;
    QVariantList wallpapers() const;

    QString language() const
    {
        return m_language;
    }
    void setLanguage(const QString &language);
    QString territory() const
    {
        return m_territory;
    }
    void setTerritory(const QString &territory);
    QString keyboard() const
    {
        return m_keyboard;
    }
    void setKeyboard(const QString &keyboard);
    bool dark() const
    {
        return m_dark;
    }
    void setDark(bool dark);
    QString accent() const
    {
        return m_accent;
    }
    void setAccent(const QString &accent);
    int scale() const
    {
        return m_scale;
    }
    void setScale(int scale);
    bool protects() const;
    bool hasFirewall() const;
    bool hasWarp() const;
    QStringList builtIn() const;
    QString state() const
    {
        return m_state;
    }
    QString step() const
    {
        return m_step;
    }
    QStringList skipped() const
    {
        return m_skipped;
    }
    QStringList turnedOn() const
    {
        return m_turnedOn;
    }
    QString error() const
    {
        return m_error;
    }

    /** Why it cannot be the name of an account, or nothing. */
    Q_INVOKABLE QString userNameProblem(const QString &name) const;
    Q_INVOKABLE QString suggestUserName(const QString &fullName) const;
    Q_INVOKABLE bool isHostName(const QString &name) const;
    Q_INVOKABLE void apply();
    /** After a failure: goes back to the pages. */
    Q_INVOKABLE void again();
    /** To the screen where the new account signs in. */
    Q_INVOKABLE void leave();
    /** Closes this one and opens the assistant of KDE. */
    Q_INVOKABLE void useClassic();
    /** "poweroff" or "reboot". */
    Q_INVOKABLE void power(const QString &how);

    /** What the helper is told. The password goes only through here. */
    QJsonObject request() const;
    /** Tells the helper to be another program, for the tests. */
    void setHelper(const QStringList &command);
    /** Only in the session of plasma-setup are the changes real. */
    static bool isReal();

Q_SIGNALS:
    void languageChanged();
    void territoryChanged();
    void timeZoneChanged();
    void keyboardChanged();
    void hostNameChanged();
    void accountChanged();
    void avatarChanged();
    void lookChanged();
    void scaleChanged();
    void protectionChanged();
    void stateChanged();

private:
    void readScale();
    void hear();
    void end(int code);

    QList<Places::Named> m_languages;
    QList<Keyboards::Keyboard> m_keyboards;
    QString m_language, m_territory, m_timeZone, m_keyboard, m_hostName;
    QString m_fullName, m_userName, m_password;
    QUrl m_avatar;
    bool m_dark = false;
    QString m_accent, m_wallpaper, m_output;
    int m_scale = 0;
    QVariantMap m_protection;
    QStringList m_helper;
    QProcess *m_process = nullptr;
    QString m_state, m_step, m_error;
    QStringList m_skipped, m_turnedOn;
};
