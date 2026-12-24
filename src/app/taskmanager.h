#pragma once

#include <QObject>
#include <QUrl>

/** The task manager that goes with this application, if it is installed. */
class TaskManager : public QObject
{
    Q_OBJECT
    /** Its first page; empty if it is not installed. */
    Q_PROPERTY(QUrl home READ home CONSTANT)
public:
    explicit TaskManager(QObject *parent = nullptr);

    QUrl home() const;
    /** What it shows about the same thing as this module; empty if there is nothing. */
    Q_INVOKABLE QUrl about(const QString &module) const;

private:
    const bool m_installed;
};
