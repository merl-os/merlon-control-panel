#include "systemclipboard.h"

#include <QTest>

using namespace Qt::StringLiterals;

/** What the widget of the taskbar says that is copied, from the formats that the applications give. */
class ClipboardTest : public QObject
{
    Q_OBJECT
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
};

QTEST_GUILESS_MAIN(ClipboardTest)
#include "clipboardtest.moc"
