#include "steps.h"

#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>

#include <csignal>
#include <cstdio>
#include <unistd.h>

using namespace Qt::StringLiterals;

/** Called by the assistant through pkexec, with what has been chosen in its standard input. */
int main(int argc, char *argv[])
{
    if (geteuid() != 0) {
        fputs("Only the first boot assistant uses this.\n", stderr);
        return 2;
    }
    // Once it has started it ends, even if the assistant is no longer there to be told.
    signal(SIGPIPE, SIG_IGN);
    QCoreApplication app(argc, argv);
    QFile in;
    if (!in.open(stdin, QIODevice::ReadOnly)) {
        return 2;
    }
    const QJsonDocument request = QJsonDocument::fromJson(in.readAll());
    const Steps::Host host = Steps::thisComputer();
    return Steps::run(request.object(), host);
}
