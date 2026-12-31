#include "taskmanager.h"
#include "companions.h"

#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class TaskManagerTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void onlyWhereItIsInstalled_data()
    {
        QTest::addColumn<QByteArray>("file");
        QTest::addColumn<bool>("installed");
        QTest::newRow("not installed") << QByteArray() << false;
        QTest::newRow("one that does not open addresses") << QByteArray("[Desktop Entry]\nType=Application\nExec=true\n") << false;
        QTest::newRow("installed") << QByteArray("[Desktop Entry]\nType=Application\nExec=true %u\nMimeType=x-scheme-handler/taskmanager;\n") << true;
    }
    void onlyWhereItIsInstalled()
    {
        QFETCH(QByteArray, file);
        QFETCH(bool, installed);
        const QTemporaryDir folder;
        qputenv("XDG_DATA_HOME", folder.path().toLocal8Bit());
        qputenv("XDG_DATA_DIRS", folder.path().toLocal8Bit());
        if (!file.isEmpty()) {
            QVERIFY(QDir(folder.path()).mkpath(u"applications"_s));
            QFile desktop(folder.filePath(u"applications/taskmanager.desktop"_s));
            QVERIFY(desktop.open(QIODevice::WriteOnly));
            desktop.write(file);
        }
        const TaskManager taskManager;
        QCOMPARE(taskManager.home().isEmpty(), !installed);
        QCOMPARE(taskManager.about(u"kcm_cpu"_s), installed ? QUrl(u"taskmanager:performance/cpu"_s) : QUrl());
        QCOMPARE(taskManager.about(u"kcm_fonts"_s), QUrl());
        QVERIFY(Store().library().isEmpty());
        if (installed) {
            QVERIFY(QFile::copy(folder.filePath(u"applications/taskmanager.desktop"_s), folder.filePath(u"applications/appstore.desktop"_s)));
            QVERIFY(Store().library().isEmpty()); // it opens those of another one
            QFile desktop(folder.filePath(u"applications/appstore.desktop"_s));
            QVERIFY(desktop.open(QIODevice::WriteOnly));
            desktop.write("[Desktop Entry]\nType=Application\nExec=true %u\nMimeType=x-scheme-handler/appstream;x-scheme-handler/appstore;\n");
            desktop.close();
            QCOMPARE(Store().library(), QUrl(u"appstore:library"_s));
        }
    }
};

QTEST_GUILESS_MAIN(TaskManagerTest)
#include "taskmanagertest.moc"
