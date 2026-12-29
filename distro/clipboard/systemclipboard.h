#pragma once

#include <QImage>
#include <QObject>
#include <QStringList>
#include <QUrl>
#include <qqmlregistration.h>

class QMimeData;

/**
 * What is copied, for the widget of the taskbar. That of Qt only sees it while one of its windows has
 * the keyboard, and the history of Plasma leaves out images and passwords.
 */
class SystemClipboard : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    /** It comes only from the formats: the rest is asked of the application that has it. */
    Q_PROPERTY(Kind kind READ kind NOTIFY changed)
    // The application has to give these each time: only for what is going to be seen.
    Q_PROPERTY(QString text READ text NOTIFY changed)
    Q_PROPERTY(QImage image READ image NOTIFY changed)
    Q_PROPERTY(QStringList urls READ urls NOTIFY changed)
public:
    enum Kind {
        Empty,
        Text,
        Image,
        /** Or links to somewhere else. */
        Files,
        /** Of a password manager, which asks not to show it. */
        Password,
        Other,
    };
    Q_ENUM(Kind)

    explicit SystemClipboard(QObject *parent = nullptr);

    static Kind kindOf(const QStringList &formats);
    Kind kind() const;
    QString text() const;
    QImage image() const;
    QStringList urls() const;

    /** Leaving it without an owner is not enough: Plasma then puts the last thing of its history in it. */
    Q_INVOKABLE void clear();

Q_SIGNALS:
    void changed();

private:
    const QMimeData *data() const;
};
