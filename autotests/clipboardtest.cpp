#include "copiedfiles.h"
#include "systemclipboard.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>

using namespace Qt::StringLiterals;

/** What the widget of the taskbar says that is copied. */
class ClipboardTest : public QObject
{
    Q_OBJECT

    QTemporaryDir m_folder;

    /** The address of a new file, or of a new folder if it ends in a slash. */
    QString made(const QString &name)
    {
        const QString path = m_folder.filePath(name);
        if (name.endsWith(u'/')) {
            QDir().mkpath(path);
            return QUrl::fromLocalFile(path.chopped(1)).toString(QUrl::FullyEncoded);
        }
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write("12345") != 5) {
            qWarning() << "It cannot be written:" << path;
        }
        return QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded);
    }

private Q_SLOTS:
    void kinds_data()
    {
        QTest::addColumn<QStringList>("formats");
        QTest::addColumn<SystemClipboard::Kind>("kind");
        QTest::newRow("nothing") << QStringList() << SystemClipboard::Empty;
        QTest::newRow("text") << QStringList{u"text/plain;charset=utf-8"_s, u"UTF8_STRING"_s} << SystemClipboard::Text;
        QTest::newRow("only as a page") << QStringList{u"text/html"_s} << SystemClipboard::Text;
        QTest::newRow("password") << QStringList{u"text/plain"_s, u"x-kde-passwordManagerHint"_s} << SystemClipboard::Password;
        QTest::newRow("files, also given as text") << QStringList{u"text/plain"_s, u"text/uri-list"_s} << SystemClipboard::Files;
        QTest::newRow("screenshot") << QStringList{u"image/png"_s} << SystemClipboard::Image;
        QTest::newRow("image of a browser") << QStringList{u"text/html"_s, u"image/png"_s} << SystemClipboard::Image;
        QTest::newRow("cells, also given as an image") << QStringList{u"text/html"_s, u"text/plain"_s, u"image/png"_s} << SystemClipboard::Text;
        QTest::newRow("of an application") << QStringList{u"application/x-something"_s} << SystemClipboard::Other;
    }
    void kinds()
    {
        QFETCH(QStringList, formats);
        QFETCH(SystemClipboard::Kind, kind);
        QCOMPARE(SystemClipboard::kindOf(formats), kind);
    }

    void fewFiles()
    {
        const QString folder = made(u"Viaje a Málaga/"_s);
        made(u"Viaje a Málaga/dentro/"_s);
        made(u"Viaje a Málaga/a.txt"_s);
        const QList<CopiedGroup> groups = CopiedFiles::groupsOf({made(u"100%.zip"_s), folder, made(u"vacía/"_s)});
        // Each one apart, and in their order.
        QCOMPARE(groups.size(), 3);
        QCOMPARE(groups[0].kind, CopiedGroup::Archive);
        QCOMPARE(groups[0].names, QStringList{u"100%.zip"_s});
        QCOMPARE(groups[0].size, 5);
        QCOMPARE(groups[1].kind, CopiedGroup::Folder);
        QCOMPARE(groups[1].url, folder);
        QCOMPARE(groups[1].names, QStringList{u"Viaje a Málaga"_s});
        QCOMPARE(groups[1].inside, 2);
        QCOMPARE(groups[1].size, -1);
        QCOMPARE(groups[2].inside, 0);
    }

    void manyFiles()
    {
        // The folder has the name of an image, and one of the images is no longer there.
        QStringList urls{made(u"notas.txt"_s), made(u"copia.png/"_s), u"file:///nowhere/IMG_0.JPG"_s, made(u"sin tipo"_s)};
        for (int i = 1; i < 2000; ++i) {
            urls << u"file:///nowhere/IMG_%1.jpg"_s.arg(i);
        }
        urls << made(u"informe.pdf"_s) << made(u"otra/"_s);
        const QList<CopiedGroup> groups = CopiedFiles::groupsOf(urls);
        QCOMPARE(groups.size(), 4);
        QCOMPARE(groups[0].kind, CopiedGroup::Folder);
        QCOMPARE(groups[0].count, 2);
        QCOMPARE(groups[0].names, (QStringList{u"copia.png"_s, u"otra"_s}));
        QCOMPARE(groups[1].kind, CopiedGroup::Image);
        QCOMPARE(groups[1].count, 2000);
        QCOMPARE(groups[1].names.size(), 5);
        QCOMPARE(groups[1].names.first(), u"IMG_0.JPG"_s);
        QCOMPARE(groups[2].kind, CopiedGroup::Document);
        QCOMPARE(groups[2].count, 2);
        // The only one of its kind is shown as when it is alone.
        QCOMPARE(groups[3].kind, CopiedGroup::File);
        QCOMPARE(groups[3].count, 1);
        QCOMPARE(groups[3].size, 5);
    }

    void addresses()
    {
        const QList<CopiedGroup> groups = CopiedFiles::groupsOf({u"https://kde.org/a.png"_s, u"smb://nas/fotos/b.png"_s, u"trash:/"_s});
        QCOMPARE(groups[0].kind, CopiedGroup::Link);
        QCOMPARE(groups[0].names, QStringList{u"https://kde.org/a.png"_s});
        QCOMPARE(groups[1].kind, CopiedGroup::Image);
        QCOMPARE(groups[1].size, -1);
        QCOMPARE(groups[2].names, QStringList{u"trash:/"_s});
    }

    void lastOnesWin()
    {
        CopiedFiles files;
        QSignalSpy spy(&files, &CopiedFiles::groupsChanged);
        QStringList many;
        for (int i = 0; i < 5000; ++i) {
            many << u"file:///nowhere/%1.png"_s.arg(i);
        }
        files.setUrls(many);
        files.setUrls({made(u"una/"_s), u"https://kde.org"_s, made(u"dos.txt"_s)});
        QVERIFY(spy.wait());
        QTest::qWait(300);
        QCOMPARE(spy.size(), 1);
        QCOMPARE(files.folders(), 1);
        QCOMPARE(files.links(), 1);
        QCOMPARE(files.files(), 1);
    }
};

QTEST_GUILESS_MAIN(ClipboardTest)
#include "clipboardtest.moc"
