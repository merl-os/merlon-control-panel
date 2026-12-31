#include "updatenotice.h"

#include <QTest>

using namespace Qt::StringLiterals;

class UpdateNoticeTest : public QObject
{
    Q_OBJECT

    static QVariantMap version(const QString &name, bool booted, bool pending)
    {
        return {{u"version"_s, name}, {u"booted"_s, booted}, {u"pending"_s, pending}};
    }
    static QVariantMap item(const QString &id, const QString &name, const QString &detail)
    {
        return {{u"id"_s, id}, {u"name"_s, name}, {u"detail"_s, detail}};
    }

private Q_SLOTS:
    void theSystemIsSaidWhenItIsReady()
    {
        const QVariantList system{item(u"system"_s, u"MerlOS, version 2"_s, u"3 packages"_s)};
        const QVariantList before{version(u"1"_s, true, false), version(u"0"_s, false, false)};
        // It will be downloaded by itself: there is nothing to do yet.
        QVERIFY(UpdateNotice::facts(system, {}, before, true).isEmpty());
        const auto byHand = UpdateNotice::facts(system, {}, before, false);
        QCOMPARE(byHand.size(), 1);
        QCOMPARE(UpdateNotice::title(byHand), u"1 update available"_s);
        QCOMPARE(UpdateNotice::text(byHand), u"MerlOS, version 2"_s);

        const auto ready = UpdateNotice::facts({}, {}, {version(u"2"_s, false, true), version(u"1"_s, true, false)}, true);
        QCOMPARE(ready.size(), 1);
        QCOMPARE(UpdateNotice::title(ready), u"Restart to finish updating"_s);
        QVERIFY(UpdateNotice::text(ready).contains(u"Version 2 "_s));
    }

    void packagesThatSomebodyAddedAreNotAnUpdate()
    {
        QVERIFY(UpdateNotice::facts({}, {}, {version(u"1"_s, false, true), version(u"1"_s, true, false)}, true).isEmpty());
    }

    void eachThingIsSaidOnce()
    {
        const QVariantList firmware{item(u"a1"_s, u"SSD"_s, u"1 → 2"_s)};
        const auto first = UpdateNotice::facts({}, firmware, {}, true);
        QCOMPARE(UpdateNotice::text(first), u"Firmware of SSD"_s);
        QCOMPARE(UpdateNotice::fresh(first, {}), first);
        const QStringList said{first.first().id};
        QVERIFY(UpdateNotice::fresh(first, said).isEmpty());

        // Only what is new, and another version is.
        const auto more = UpdateNotice::facts({}, firmware, {version(u"2"_s, false, true), version(u"1"_s, true, false)}, true);
        QCOMPARE(more.size(), 2);
        QCOMPARE(UpdateNotice::fresh(more, said).size(), 1);
        QVERIFY(UpdateNotice::fresh(more, said).first().restart);
        QCOMPARE(UpdateNotice::fresh(UpdateNotice::facts({}, {item(u"a1"_s, u"SSD"_s, u"1 → 3"_s)}, {}, true), said).size(), 1);

        // The number of packages is not another update.
        const auto one = UpdateNotice::facts({item(u"system"_s, u"MerlOS, version 2"_s, u"3 packages"_s)}, {}, {}, false);
        const auto two = UpdateNotice::facts({item(u"system"_s, u"MerlOS, version 2"_s, u"4 packages"_s)}, {}, {}, false);
        QCOMPARE(one, two);
    }

    void names()
    {
        const auto text = [](int count) {
            QVariantList items;
            for (int i = 0; i < count; ++i) {
                items << item(QString::number(i), QString(QChar(u'A' + i)), u"1"_s);
            }
            return UpdateNotice::text(UpdateNotice::facts(items, {}, {}, true));
        };
        QCOMPARE(text(3), u"A, B, C"_s);
        QCOMPARE(text(4), u"A, B, C and 1 more"_s);
        QCOMPARE(text(5), u"A, B, C and 2 more"_s);
    }
};

QTEST_GUILESS_MAIN(UpdateNoticeTest)
#include "updatenoticetest.moc"
