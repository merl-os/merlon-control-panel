#pragma once

#include <QByteArray>
#include <QJsonObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <optional>

/**
 * What the assistant asks for, done as administrator.
 *
 * What comes in is not trusted: whoever writes it is not an administrator, so everything is checked again here. Without an
 * account nobody can use the computer, so that is the only thing whose failure stops everything, and it leaves no trace. The
 * rest can be done later in Settings, so it is only told.
 */
namespace Steps
{
struct Ran {
    /** -1 if it could not be started or did not end in time. */
    int code = -1;
    QByteArray out;
    QString error;
    bool ok() const
    {
        return code == 0;
    }
};

struct Person {
    unsigned int uid = 0;
    QString home;
};

/** The computer, or a pretended one in the tests. */
struct Host {
    /** Before every path that is read or written here. */
    QString root;
    /** Runs a program and waits for it: with what goes in and, at most, for how many seconds. */
    std::function<Ran(const QStringList &command, const QByteArray &input, int seconds)> run;
    /** Optional streaming runner: calls onLine for each stdout line as soon as it arrives. */
    std::function<Ran(const QStringList &command, const QByteArray &input, int seconds, const std::function<void(const QByteArray &)> &onLine)> runStreaming;
    std::function<std::optional<Person>(const QString &user)> person;
    /** Whether somebody can already sign in. */
    std::function<bool()> hasPeople;
    /** To the assistant: {"step": …}, {"on": …} for each protection that works, {"skipped": …} or {"error": …}. */
    std::function<void(const QJsonObject &)> say;
};
Host thisComputer();

/** Why it cannot be done, or nothing. */
QString problem(const QJsonObject &request, const Host &host);
/** 0 if there is an account to sign in with. */
int run(const QJsonObject &request, const Host &host);
}
