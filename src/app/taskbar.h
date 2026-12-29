#pragma once

#include <QDBusConnection>
#include <QJsonObject>
#include <QObject>

/** The look of the taskbar. It belongs to Plasma, that is asked to change it and does it at once. */
class Taskbar : public QObject
{
    Q_OBJECT
    /** False until Plasma answers, and where there is no taskbar. */
    Q_PROPERTY(bool available READ isAvailable NOTIFY changed)
    /** Of the icons of the applications, and with them, of the whole bar. */
    Q_PROPERTY(Size size READ size WRITE setSize NOTIFY changed)
    /** Between those icons: 0, 1 or 3, as in Plasma. */
    Q_PROPERTY(int spacing READ spacing WRITE setSpacing NOTIFY changed)
    /** Of the icons next to the clock, in pixels. */
    Q_PROPERTY(int systemIconSize READ systemIconSize WRITE setSystemIconSize NOTIFY changed)
    /** Whether they can be resized: those of Plasma cannot. */
    Q_PROPERTY(bool hasOwnIcons READ hasOwnIcons NOTIFY changed)
    /** The one that tells whether something is copied. Without it, that of Plasma is among the others. */
    Q_PROPERTY(bool showsClipboard READ showsClipboard WRITE setShowsClipboard NOTIFY changed)
    /** Whether there is a place for the icons of what runs in the background. */
    Q_PROPERTY(bool hasTray READ hasTray NOTIFY changed)
    /** None of them is behind the arrow. */
    Q_PROPERTY(bool showsAll READ showsAll WRITE setShowsAll NOTIFY changed)
    /** The thin line after the clock that hides the windows. */
    Q_PROPERTY(bool showsDesktopButton READ showsDesktopButton WRITE setShowsDesktopButton NOTIFY changed)
    Q_PROPERTY(bool isDefault READ isDefault NOTIFY changed)
public:
    enum Size {
        Small,
        Medium,
        Large,
    };
    Q_ENUM(Size)

    explicit Taskbar(const QDBusConnection &bus = QDBusConnection::sessionBus(), QObject *parent = nullptr);

    bool isAvailable() const;
    Size size() const;
    void setSize(Size size);
    int spacing() const;
    void setSpacing(int spacing);
    int systemIconSize() const;
    void setSystemIconSize(int size);
    bool hasOwnIcons() const;
    bool showsClipboard() const;
    void setShowsClipboard(bool shown);
    bool hasTray() const;
    bool showsAll() const;
    void setShowsAll(bool all);
    bool showsDesktopButton() const;
    void setShowsDesktopButton(bool shown);
    bool isDefault() const;

    /** Asks how it is now: it can also be changed from the taskbar itself. */
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void reset();
    /** Opens the window of Plasma where the user picks the ones in sight. */
    Q_INVOKABLE void chooseIcons();

Q_SIGNALS:
    void changed();

private:
    void run(const QString &change);

    QDBusConnection m_bus;
    QJsonObject m_state;
};
