#include "trayfilter.h"
#include "trayicons.h"
#include "traylist.h"

#include <QPainter>
#include <QStandardItemModel>
#include <QTest>

/** The icons of the taskbar: which ones are in sight, and how big each one is drawn. */
class TrayTest : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void place_data();
    void place();
    void groups();
    void idleWidget_data();
    void idleWidget();
    void list();
    void stillWhileOpen();
    void sameWeight_data();
    void sameWeight();
    void meterDoesNotResize();
    void plain();
    void lostIcon();
    void flatpakId();
};

namespace
{
enum Status { Passive = 1, Active = 2, NeedsAttention = 3, Hidden = 6 };
enum Role { ItemId = Qt::UserRole + 1, ItemType, ItemStatus, EffectiveStatus };

std::unique_ptr<QStandardItemModel> model(const QString &id, const QString &type, int status, int effective)
{
    auto items = std::make_unique<QStandardItemModel>();
    items->setItemRoleNames({{ItemId, "itemId"}, {ItemType, "itemType"}, {ItemStatus, "status"}, {EffectiveStatus, "effectiveStatus"}});
    auto *item = new QStandardItem;
    item->setData(id, ItemId);
    item->setData(type, ItemType);
    item->setData(status, ItemStatus);
    item->setData(effective, EffectiveStatus);
    items->appendRow(item);
    return items;
}

QIcon painted(const std::function<void(QPainter &)> &paint)
{
    QPixmap pixmap(64, 64);
    pixmap.fill(Qt::transparent);
    QPainter painter(&pixmap);
    painter.setRenderHint(QPainter::Antialiasing);
    paint(painter);
    painter.end();
    return QIcon(pixmap);
}

const auto disc = [](QPainter &p) {
    p.setPen(Qt::NoPen);
    p.setBrush(Qt::white);
    p.drawEllipse(0, 0, 64, 64);
};
const auto outline = [](QPainter &p) {
    p.setPen(QPen(Qt::white, 4));
    p.drawRect(6, 6, 52, 52);
};
const auto wide = [](QPainter &p) {
    p.setPen(QPen(Qt::white, 4));
    p.drawRect(2, 18, 60, 28);
};
const auto tiny = [](QPainter &p) {
    p.setPen(QPen(Qt::white, 3));
    p.drawRect(16, 16, 32, 32);
};
}

void TrayTest::place_data()
{
    QTest::addColumn<QString>("id");
    QTest::addColumn<int>("status");
    QTest::addColumn<int>("effective");
    QTest::addColumn<QStringList>("shown");
    QTest::addColumn<QStringList>("hidden");
    QTest::addColumn<bool>("showAll");
    QTest::addColumn<QString>("where");

    const QStringList none;
    const QString taskbar = QStringLiteral("taskbar"), popup = QStringLiteral("popup"), nowhere = QStringLiteral("nowhere");
    const QString app = QStringLiteral("app"), camera = QStringLiteral("org.kde.plasma.cameraindicator");
    QTest::newRow("an application, unless it is chosen") << app << int(Active) << int(Active) << none << none << false << popup;
    QTest::newRow("chosen") << app << int(Active) << int(Active) << QStringList{app} << none << false << taskbar;
    QTest::newRow("chosen, and idle") << app << int(Passive) << int(Active) << QStringList{app} << none << false << taskbar;
    QTest::newRow("needs the user") << app << int(NeedsAttention) << int(NeedsAttention) << none << none << false << taskbar;
    QTest::newRow("all of them") << app << int(Active) << int(Active) << none << none << true << taskbar;
    QTest::newRow("all of them, idle") << app << int(Passive) << int(Active) << none << none << true << popup;
    QTest::newRow("all of them, nothing to say") << app << int(Hidden) << int(Active) << none << none << true << nowhere;
    QTest::newRow("disabled") << app << int(Active) << int(Hidden) << none << none << true << nowhere;
    QTest::newRow("camera in use") << camera << int(Active) << int(Active) << none << none << false << taskbar;
    QTest::newRow("camera not in use") << camera << int(Passive) << int(Passive) << none << none << false << popup;
    QTest::newRow("camera in use, taken out") << camera << int(Active) << int(Passive) << none << QStringList{camera} << false << popup;
}

void TrayTest::place()
{
    QFETCH(QString, id);
    QFETCH(int, status);
    QFETCH(int, effective);
    QFETCH(QStringList, shown);
    QFETCH(QStringList, hidden);
    QFETCH(bool, showAll);
    QFETCH(QString, where);

    const auto source = model(id, QStringLiteral("StatusNotifier"), status, effective);
    TrayFilter taskbar, popup;
    popup.setProperty("place", TrayFilter::Popup);
    for (TrayFilter *filter : {&taskbar, &popup}) {
        filter->setSourceModel(source.get());
        filter->setProperty("shownItems", shown);
        filter->setProperty("hiddenItems", hidden);
        filter->setProperty("showAll", showAll);
    }
    QCOMPARE(taskbar.count(), int(where == u"taskbar"));
    QCOMPARE(popup.count(), int(where == u"popup"));
}

void TrayTest::groups()
{
    const auto widget = model(QStringLiteral("org.kde.plasma.clipboard"), QStringLiteral("Plasmoid"), Active, Active);
    TrayFilter filter;
    filter.setSourceModel(widget.get());
    filter.setProperty("place", TrayFilter::Popup);
    QCOMPARE(filter.count(), 1);
    filter.setProperty("group", TrayFilter::Applications);
    QCOMPARE(filter.count(), 0);
    filter.setProperty("group", TrayFilter::System);
    QCOMPARE(filter.count(), 1);
}

void TrayTest::idleWidget_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QStringList>("shown");
    QTest::addColumn<bool>("showAll");
    QTest::addColumn<int>("onTaskbar");
    QTest::addColumn<int>("inPopup");

    const QStringList none, chosen{QStringLiteral("org.kde.plasma.printmanager")};
    QTest::newRow("idle") << int(Passive) << none << false << 0 << 0;
    QTest::newRow("idle, with all of them in sight") << int(Passive) << none << true << 0 << 0;
    QTest::newRow("idle, but chosen") << int(Passive) << chosen << false << 1 << 0;
    QTest::newRow("in use") << int(Active) << none << false << 0 << 1;
    QTest::newRow("needs the user") << int(NeedsAttention) << none << false << 1 << 0;
}

/** Behind the arrow there are applications, and the widgets of Plasma only while they are of use. */
void TrayTest::idleWidget()
{
    QFETCH(int, status);
    QFETCH(QStringList, shown);
    QFETCH(bool, showAll);
    QFETCH(int, onTaskbar);
    QFETCH(int, inPopup);

    const auto source = model(QStringLiteral("org.kde.plasma.printmanager"), QStringLiteral("Plasmoid"), status, status);
    TrayFilter taskbar, popup;
    popup.setProperty("place", TrayFilter::Popup);
    for (TrayFilter *filter : {&taskbar, &popup}) {
        filter->setSourceModel(source.get());
        filter->setProperty("shownItems", shown);
        filter->setProperty("showAll", showAll);
    }
    QCOMPARE(taskbar.count(), onTaskbar);
    QCOMPARE(popup.count(), inPopup);
}

/** Each kind together, or the window to choose them would repeat its headers. */
void TrayTest::list()
{
    const auto items = model(QStringLiteral("z"), QStringLiteral("StatusNotifier"), Active, Active);
    items->item(0)->setText(QStringLiteral("Zoom"));
    const auto add = [&items](const QString &name, const QString &type) {
        auto *item = new QStandardItem(name);
        item->setData(type, ItemType);
        items->appendRow(item);
    };
    add(QStringLiteral("Weather"), QStringLiteral("Plasmoid"));
    add(QStringLiteral("Editor"), QStringLiteral("StatusNotifier"));
    TrayList list;
    list.setSourceModel(items.get());
    // As when one is started with the window open.
    add(QStringLiteral("Bluetooth"), QStringLiteral("Plasmoid"));
    add(QStringLiteral("Steam"), QStringLiteral("StatusNotifier"));

    QStringList names;
    for (int row = 0; row < list.rowCount(); ++row) {
        names << list.index(row, 0).data().toString();
    }
    QCOMPARE(names, QStringList({QStringLiteral("Editor"), QStringLiteral("Steam"), QStringLiteral("Zoom"), QStringLiteral("Bluetooth"), QStringLiteral("Weather")}));
}

void TrayTest::stillWhileOpen()
{
    const auto source = model(QStringLiteral("app"), QStringLiteral("StatusNotifier"), Active, Active);
    TrayFilter popup;
    popup.setProperty("place", TrayFilter::Popup);
    popup.setSourceModel(source.get());
    popup.setProperty("frozen", true);
    source->item(0)->setData(int(NeedsAttention), ItemStatus);
    QCOMPARE(popup.count(), 1);
    popup.setProperty("frozen", false);
    QCOMPARE(popup.count(), 0);
}

void TrayTest::sameWeight_data()
{
    QTest::addColumn<QIcon>("icon");
    QTest::newRow("disc") << painted(disc);
    QTest::newRow("outline") << painted(outline);
    QTest::newRow("wide") << painted(wide);
    QTest::newRow("tiny") << painted(tiny);
}

void TrayTest::sameWeight()
{
    QFETCH(QIcon, icon);
    const TrayIcons::Ink ink = TrayIcons::measure(icon);
    const qreal scale = TrayIcons::balance(ink);
    // In a place of 20: about 16 across, and never against its edges.
    const qreal width = ink.bounds.width() * scale * 20, height = ink.bounds.height() * scale * 20;
    QVERIFY2(std::max(width, height) <= 18.01, qPrintable(QString::number(std::max(width, height))));
    QVERIFY2(std::sqrt(width * height) >= 12, qPrintable(QString::number(std::sqrt(width * height))));
    QVERIFY2(std::sqrt(width * height) <= 16.1, qPrintable(QString::number(std::sqrt(width * height))));
}

void TrayTest::meterDoesNotResize()
{
    const auto meter = [](int level) {
        return QVariant::fromValue(painted([level](QPainter &p) {
            p.fillRect(20, 64 - level, 24, level, Qt::cyan);
        }));
    };
    TrayIcons icons;
    const qreal full = icons.weight(QStringLiteral("cpu"), meter(60));
    QCOMPARE(icons.weight(QStringLiteral("cpu"), meter(8)), full);
    QCOMPARE(icons.weight(QStringLiteral("cpu"), meter(35)), full);
}

void TrayTest::plain()
{
    const TrayIcons icons;
    QVERIFY(icons.plain(QVariant::fromValue(painted(disc))));
    QVERIFY(!icons.plain(QVariant::fromValue(painted([](QPainter &p) {
        p.fillRect(4, 4, 56, 56, Qt::red);
    }))));
    QVERIFY(!icons.plain(QVariant::fromValue(painted([](QPainter &p) {
        p.fillRect(4, 4, 56, 56, Qt::white);
        p.fillRect(20, 20, 20, 20, Qt::black);
    }))));
}

void TrayTest::lostIcon()
{
    QIcon::setThemeSearchPaths({QStringLiteral("/usr/share/icons")});
    QIcon::setThemeName(QStringLiteral("breeze"));
    if (!QIcon::hasThemeIcon(QStringLiteral("klipper"))) {
        QSKIP("Needs the icons of Breeze");
    }
    TrayIcons icons;
    const QString name = QStringLiteral("klipper_tray_mono");
    // What cannot be found arrives as an icon with nothing in it.
    const QVariant empty = QVariant::fromValue(QIcon());
    QCOMPARE(icons.resolve(empty, name, QStringLiteral("something"), QString()).toString(), QStringLiteral("klipper"));
    QCOMPARE(icons.resolve(empty, name, QStringLiteral("Dolphin"), QString()).toString().isEmpty(), false);
    QCOMPARE(icons.resolve(empty, QStringLiteral("nothing_like_this"), QStringLiteral("nobody"), QString()).toString(), QStringLiteral("application-x-executable"));
    // And one that is there is left alone.
    const QVariant fine = QVariant::fromValue(painted(disc));
    QVERIFY(!icons.resolve(fine, name, QStringLiteral("something"), QString()).value<QIcon>().isNull());
}

void TrayTest::flatpakId()
{
    QCOMPARE(TrayIcons::flatpakId(QStringLiteral("0::/user.slice/user@1000.service/app.slice/app-flatpak-com.valvesoftware.Steam-2339148131.scope\n")),
             QStringLiteral("com.valvesoftware.Steam"));
    QCOMPARE(TrayIcons::flatpakId(QStringLiteral("0::/user.slice/user@1000.service/app.slice/app-org.kde.dolphin-12.scope\n")), QString());
}

QTEST_MAIN(TrayTest)
#include "traytest.moc"
