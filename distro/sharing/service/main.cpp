#include "sharing.h"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QProcess>
#include <QTimer>

#include <sys/stat.h>

using namespace Qt::StringLiterals;

namespace
{
bool run(const QString &program, const QStringList &arguments, const QByteArray &input, QByteArray *output)
{
    QProcess process;
    if (!output) {
        process.setStandardOutputFile(QProcess::nullDevice());
    }
    process.setStandardErrorFile(QProcess::nullDevice());
    process.start(program, arguments);
    process.write(input);
    process.closeWriteChannel();
    if (!process.waitForFinished(60'000)) {
        qWarning().noquote() << program << "does not end:" << process.errorString();
        return false;
    }
    if (output) {
        *output = process.readAllStandardOutput();
    }
    return process.exitStatus() == QProcess::NormalExit && process.exitCode() == 0;
}
}

int main(int argc, char **argv)
{
    // The one of whoever starts it does not matter: programs and files are always the same.
    qputenv("PATH", "/usr/bin:/usr/sbin");
    qputenv("LC_ALL", "C.UTF-8");
    umask(022);
    QCoreApplication app(argc, argv);

    Sharing sharing({}, run, Accounts::people, Accounts::groups, Firewall::networks);
    auto bus = QDBusConnection::systemBus();
    if (!bus.registerObject(u"/org/plasmacenter/Sharing"_s, &sharing, QDBusConnection::ExportScriptableContents)
        || !bus.registerService(u"org.plasmacenter.Sharing"_s)) {
        qCritical().noquote() << "Cannot answer in the system bus:" << bus.lastError().message();
        return 1;
    }
    QTimer::singleShot(0, &sharing, &Sharing::apply);

    // With nothing shared there is nothing to look after.
    QTimer idle;
    idle.callOnTimeout(&app, [&sharing] {
        if (!sharing.isNeeded()) {
            QCoreApplication::quit();
        }
    });
    idle.start(60'000);
    return QCoreApplication::exec();
}
