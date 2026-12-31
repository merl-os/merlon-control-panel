#include "updates.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

/** With programs that only pretend to be rpm-ostree and flatpak. */
class UpdatesTest : public QObject
{
    Q_OBJECT

    std::unique_ptr<QTemporaryDir> m_programs;
    const QByteArray m_path = qgetenv("PATH");

    void write(const QString &name, const QByteArray &text)
    {
        QFile file(m_programs->filePath(name));
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
        file.close();
        QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    /** In a shell where "$dir" is the folder of the programs, and "log" writes down the call. */
    void fake(const QString &program, const QByteArray &script)
    {
        write(program,
              "#!/bin/bash\ndir=" + m_programs->path().toUtf8() + "\nlog() { echo \"$*\" >>\"$dir/calls\"; }\nlog \"${0##*/}\" \"$@\"\n" + script + '\n');
    }

    QStringList calls()
    {
        QFile file(m_programs->filePath(u"calls"_s));
        return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()).split(u'\n', Qt::SkipEmptyParts) : QStringList();
    }

    static QByteArray status(QJsonObject update, bool staged = false, const QJsonValue &transaction = QJsonValue::Null)
    {
        const auto deployment = [](const QString &version, bool booted, bool isStaged) {
            return QJsonObject{{u"version"_s, version},
                               {u"booted"_s, booted},
                               {u"staged"_s, isStaged},
                               {u"timestamp"_s, 1797988503},
                               {u"checksum"_s, QString(u"layered-"_s + version)},
                               {u"base-checksum"_s, QString(u"base-"_s + version)}};
        };
        QJsonArray deployments{deployment(u"45.1"_s, true, false), deployment(u"45.0"_s, false, false)};
        if (staged) {
            deployments.prepend(deployment(u"45.2"_s, false, true));
        }
        const QJsonValue cached = update.isEmpty() ? QJsonValue(QJsonValue::Null) : QJsonValue(update);
        return QJsonDocument(QJsonObject{{u"deployments"_s, deployments}, {u"transaction"_s, transaction}, {u"cached-update"_s, cached}}).toJson();
    }

    static QJsonObject newBase()
    {
        const auto version = [](const QString &text) {
            return QJsonArray{text, u"x86_64"_s};
        };
        return {{u"version"_s, u"45.2"_s},
                {u"checksum"_s, u"base-45.2"_s},
                {u"ref-has-new-commit"_s, true},
                {u"advisories"_s, QJsonArray{QJsonArray{u"FEDORA-1"_s, 1, 2}, QJsonArray{u"FEDORA-2"_s, 2, 0}}},
                {u"rpm-diff"_s,
                 QJsonObject{{u"upgraded"_s, QJsonArray{QJsonArray{1, u"bash"_s, version(u"5.2"_s), version(u"5.3"_s)}}},
                             {u"added"_s, QJsonArray{QJsonArray{1, u"new"_s, u"1.0"_s, u"x86_64"_s}}},
                             {u"removed"_s, QJsonArray{QJsonArray{1, u"old"_s, u"0.9"_s, u"x86_64"_s}}}}}};
    }

    std::unique_ptr<Updates> updates()
    {
        std::vector<std::unique_ptr<UpdateSource>> sources;
        sources.push_back(std::make_unique<OstreeSource>(m_programs->path()));
        sources.push_back(std::make_unique<FlatpakSource>());
        sources.push_back(std::make_unique<FirmwareSource>());
        return std::make_unique<Updates>(std::move(sources));
    }

    static QStringList ids(const QVariantList &items)
    {
        QStringList result;
        for (const QVariant &item : items) {
            result << item.toMap()[u"id"_s].toString();
        }
        return result;
    }

    static constexpr auto s_apps =
        "[[ $1 == remote-ls ]] || exit 1\n"
        "printf 'KCalc\\torg.kde.kcalc\\t26.08\\tstable\\tapp/org.kde.kcalc/x86_64/stable\\t1,2 MB\\tflathub\\t111111111111\\n'\n"
        "printf 'Runtime\\torg.kde.Platform\\t\\t6.9\\truntime/org.kde.Platform/x86_64/6.9\\t90 MB\\tflathub\\t222222222222\\n'\n"
        "printf 'KMines\\torg.kde.kmines\\t4.0\\tstable\\tapp/org.kde.kmines/x86_64/stable\\t9 MB\\tfedora\\t333333333333\\n'\n";

    /** As fwupd 2.1.10 answers, with its test device. */
    static constexpr auto s_firmware = R"(case $1 in
        get-updates) if [[ -e "$dir/installed" ]]; then echo '{"Devices":[]}'; else echo '{"Devices":[
            {"Name":"SSD","DeviceId":"a1","Version":"1","Releases":[{"Version":"2","Description":"<p>Fixes &amp; more:</p><ul><li>One</li><li>Two</li></ul>",
             "UpdateMessage":"Plug it again"}]},
            {"Name":"Dock","DeviceId":"b2","Version":"5","Releases":[{"Version":"6"}]}]}'; fi ;;
        check-reboot-needed) [[ -e "$dir/installed" ]] || { echo '{"Error":{"Message":"No reboot is necessary"}}'; exit 2; } ;;
        update) [[ $2 == a1 ]] || { echo '{"Error":{"Message":"The battery is low"}}'; exit 1; }; : >"$dir/installed" ;;
    esac)";

private Q_SLOTS:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);
    }

    void init()
    {
        m_programs = std::make_unique<QTemporaryDir>();
        // Nothing but the fakes: neither the container nor the host may be asked.
        qputenv("PATH", m_programs->path().toUtf8());
        write(u"status.json"_s, status({}));
    }

    void cleanup()
    {
        qputenv("PATH", m_path);
    }

    void readsTheUpdateOfTheSystem()
    {
        const auto read = OstreeSource::parse(status(newBase()));
        QVERIFY(read.valid);
        QVERIFY(!read.restartPending);
        QCOMPARE(read.items.size(), 1);
        QVERIFY(read.items.first().name.contains(u"45.2"_s));
        QCOMPARE(read.items.first().detail, u"3 packages · 1 security fix"_s);
        QCOMPARE(read.items.first().changes, QStringList({u"bash  5.2 → 5.3"_s, u"new  1.0 (new)"_s, u"old (removed)"_s}));
        QCOMPARE(read.versions.size(), 2);
        QCOMPARE(read.versions.first().toMap()[u"booted"_s].toBool(), true);
    }

    void anInstalledUpdateIsNotOfferedAgain()
    {
        const auto read = OstreeSource::parse(status(newBase(), true));
        QVERIFY(read.restartPending);
        QVERIFY(read.items.isEmpty());
        QCOMPARE(read.versions.first().toMap()[u"pending"_s].toBool(), true);

        // Unless there is a newer one.
        QJsonObject newer = newBase();
        newer[u"checksum"_s] = u"base-45.3"_s;
        QCOMPARE(OstreeSource::parse(status(newer, true)).items.size(), 1);
    }

    void withoutTheProgramsThereIsNothing()
    {
        const auto all = updates();
        QVERIFY(!all->includesSystem());
        all->check();
        QCOMPARE(all->state(), Updates::UpToDate);
        QVERIFY(all->items().isEmpty());
    }

    void loadingAsksNothingOfTheNetwork()
    {
        fake(u"rpm-ostree"_s, "/usr/bin/cat \"$dir/status.json\"");
        fake(u"flatpak"_s, s_apps);
        write(u"status.json"_s, status(newBase()));
        const auto all = updates();
        all->load();
        QTRY_COMPARE(all->state(), Updates::Available);
        QCOMPARE(ids(all->items()), QStringList{u"system"_s});
        QCOMPARE(calls(), QStringList{u"rpm-ostree status --json"_s});
    }

    void checkingJoinsAllTheSources()
    {
        fake(u"rpm-ostree"_s, "[[ $1 == status ]] && exec /usr/bin/cat \"$dir/status.json\"; exit 77");
        fake(u"flatpak"_s, s_apps);
        fake(
            u"fwupdmgr"_s,
            R"([[ $1 == get-updates ]] || exit 2; echo '{"Devices":[{"Name":"SSD","DeviceId":"a1","Version":"1","Releases":[{"Version":"2"}]},{"Name":"Dock"}]}')");
        const auto all = updates();
        QVERIFY(all->includesSystem());
        QList<Updates::State> states;
        connect(all.get(), &Updates::changed, this, [&] {
            if (states.isEmpty() || states.last() != all->state()) {
                states << all->state();
            }
        });
        all->load();
        all->check(); // even if it is still loading
        QTRY_COMPARE(all->state(), Updates::Available);
        QCOMPARE(states, QList<Updates::State>({Updates::Unknown, Updates::Checking, Updates::Available}));
        // The components go together at the end.
        QCOMPARE(ids(all->items()), QStringList({u"org.kde.kcalc"_s, u"org.kde.kmines"_s, u"runtimes"_s}));
        QCOMPARE(ids(all->optionalItems()), QStringList{u"a1"_s});
        QVERIFY(all->error().isEmpty());
        QVERIFY(!all->lastCheck().isEmpty());
    }

    void whatIsAlreadyInstalledIsNotAnUpdate_data()
    {
        QTest::addColumn<QByteArray>("user");
        QTest::addColumn<QByteArray>("system");
        QTest::addColumn<bool>("listed");

        const auto info = [](const char *origin, const char *alternative) {
            return "echo 'KMines - A game'; echo; echo '    Ref: app/org.kde.kmines/x86_64/stable'; echo ' Origin: "_ba + origin
                + "'; echo ' Commit: 4444444444444444'; "_ba + (*alternative ? "echo ' Alt-id: "_ba + alternative + "'; "_ba : QByteArray());
        };
        const QByteArray current = info("fedora", "3333333333335555");
        const QByteArray old = info("fedora", "6666666666665555");
        const QByteArray none = "echo 'error: not installed' >&2; exit 1; ";
        QTest::newRow("it is what the system has") << none << current << false;
        QTest::newRow("it is what the user has") << current << none << false;
        QTest::newRow("newer") << none << old << true;
        QTest::newRow("without another id") << none << info("fedora", "") << true;
        QTest::newRow("only one of the two is old") << current << old << true;
        QTest::newRow("the other one is from somewhere else") << info("flathub", "") << current << false;
    }

    // Flatpak 1.18 lists all that comes from Fedora, even if it is up to date.
    void whatIsAlreadyInstalledIsNotAnUpdate()
    {
        QFETCH(QByteArray, user);
        QFETCH(QByteArray, system);
        QFETCH(bool, listed);
        fake(u"flatpak"_s,
             "if [[ $1 == info && $3 == app/org.kde.kmines/* ]]; then [[ $LC_ALL == C ]] || exit 1\n"_ba + "case $2 in --user) " + user + ";; --system) "
                 + system + ";; esac; exit; fi\n" + s_apps);
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::Available);
        QStringList expected{u"org.kde.kcalc"_s, u"runtimes"_s};
        if (listed) {
            expected.insert(1, u"org.kde.kmines"_s);
        }
        QCOMPARE(ids(all->items()), expected);
        QVERIFY(all->error().isEmpty());
    }

    void aFailedCheckIsNotUpToDate()
    {
        fake(u"rpm-ostree"_s, "[[ $1 == status ]] && exec /usr/bin/cat \"$dir/status.json\"; echo 'error: No network' >&2; exit 1");
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::Failed);
        QCOMPARE(all->error(), u"No network"_s);
    }

    void installsOneSourceAfterTheOther()
    {
        write(u"status.json"_s, status(newBase()));
        write(u"after.json"_s, status(newBase(), true));
        fake(u"rpm-ostree"_s, R"(case "$*" in
            status*) exec /usr/bin/cat "$dir/status.json" ;;
            upgrade) echo 'Importing packages...done'; echo 'Staging deployment...done'; /usr/bin/cp "$dir/after.json" "$dir/status.json" ;;
        esac)");
        fake(u"flatpak"_s,
             "if [[ $1 == update ]]; then echo 'Updating app/org.kde.kcalc/x86_64/stable'; echo 'Updating app/org.kde.kmines/x86_64/stable'; exit; fi\n"_ba
                 + s_apps);
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::Available);
        QCOMPARE(all->items().size(), 4);

        QStringList current;
        double last = 0;
        connect(all.get(), &Updates::progressChanged, this, [&] {
            if (all->state() == Updates::Installing) {
                QVERIFY(all->progress() < 0 || all->progress() >= last);
                last = std::max(last, all->progress());
            }
        });
        connect(all.get(), &Updates::changed, this, [&] {
            for (const QVariant &item : all->items()) {
                if (item.toMap()[u"current"_s].toBool()) {
                    current << item.toMap()[u"id"_s].toString();
                }
            }
        });
        const QSignalSpy installed(all.get(), &Updates::installed);
        all->install();
        all->install(); // a second click changes nothing
        QTRY_COMPARE(installed.size(), 1);
        QCOMPARE(all->state(), Updates::UpToDate);
        QVERIFY(all->isRestartPending());
        QVERIFY(all->items().isEmpty());
        current.removeDuplicates();
        QCOMPARE(current, QStringList({u"system"_s, u"org.kde.kcalc"_s, u"org.kde.kmines"_s}));
        QCOMPARE(calls().filter(u"upgrade"_s).size(), 2); // the check and the installation
        QCOMPARE(calls().filter(u"flatpak update --noninteractive --assumeyes"_s).size(), 1);
    }

    void firmwareIsOnlyInstalledIfAsked()
    {
        fake(u"fwupdmgr"_s, s_firmware);
        fake(u"flatpak"_s, "[[ $1 == update ]] && exit; "_ba + s_apps);
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::Available);
        QCOMPARE(ids(all->optionalItems()), QStringList({u"a1"_s, u"b2"_s}));
        QCOMPARE(all->optionalItems().first().toMap()[u"changes"_s].toStringList(),
                 QStringList({u"Fixes & more:"_s, u"• One"_s, u"• Two"_s, u"Plug it again"_s}));
        QVERIFY(!all->isRestartPending());
        QCOMPARE(calls().filter(u"fwupdmgr"_s).first(), u"fwupdmgr refresh --json"_s);

        const QSignalSpy installed(all.get(), &Updates::installed);
        all->install();
        QTRY_COMPARE(installed.size(), 1);
        QVERIFY(calls().filter(u"fwupdmgr update"_s).isEmpty());

        all->installOptional(u"nothing"_s);
        QCOMPARE(all->state(), Updates::UpToDate);
        all->installOptional(u"a1"_s);
        QCOMPARE(all->state(), Updates::Installing);
        QCOMPARE(all->optionalItems().first().toMap()[u"current"_s].toBool(), true);
        QCOMPARE(all->optionalItems().last().toMap()[u"current"_s].toBool(), false);
        all->installOptional(u"b2"_s); // one at a time
        QTRY_COMPARE(installed.size(), 2);
        const QStringList updates = calls().filter(u"fwupdmgr update"_s);
        QCOMPARE(updates.size(), 1);
        QVERIFY(updates.first().startsWith(u"fwupdmgr update a1 --json --assume-yes"_s));
        QVERIFY(all->error().isEmpty());
        QVERIFY(all->optionalItems().isEmpty());
        QVERIFY(all->isRestartPending());
    }

    void firmwareThatFailsSaysWhy()
    {
        fake(u"fwupdmgr"_s, s_firmware);
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::UpToDate);
        const QSignalSpy installed(all.get(), &Updates::installed);
        all->installOptional(u"b2"_s);
        QTRY_COMPARE(installed.size(), 1);
        QCOMPARE(all->error(), u"The battery is low"_s);
        QCOMPARE(ids(all->optionalItems()), QStringList({u"a1"_s, u"b2"_s}));
        QVERIFY(!all->isRestartPending());
    }

    void theStoreTakesTheApps()
    {
        fake(u"flatpak"_s, s_apps);
        const Updates without(false);
        QVERIFY(!without.includesApps());
        const Updates with(true);
        QVERIFY(with.includesApps());
    }

    void automaticUpdatesOfTheSystem()
    {
        const QString root = m_programs->path();
        QVERIFY(!OstreeSource::isAutomatic(root));
        QVERIFY(QDir(root).mkpath(u"etc/systemd/system/timers.target.wants"_s));
        write(u"etc/rpm-ostreed.conf"_s, "# Something\n[Daemon]\n#AutomaticUpdatePolicy=none\nAutomaticUpdatePolicy=stage\n");
        QVERIFY(!OstreeSource::isAutomatic(root));
        QVERIFY(QFile::link(u"/usr/lib/systemd/system/nothing.timer"_s, root + u"/etc/systemd/system/timers.target.wants/rpm-ostreed-automatic.timer"_s));
        QVERIFY(OstreeSource::isAutomatic(root));
        write(u"etc/rpm-ostreed.conf"_s, "[Daemon]\nAutomaticUpdatePolicy=check\n");
        QVERIFY(!OstreeSource::isAutomatic(root));
    }

    void whatFailsToInstallIsStillThere()
    {
        fake(u"flatpak"_s, "[[ $1 == update ]] && { echo 'error: No space left' >&2; exit 1; }\n"_ba + s_apps);
        const auto all = updates();
        all->check();
        QTRY_COMPARE(all->state(), Updates::Available);
        const QSignalSpy installed(all.get(), &Updates::installed);
        all->install();
        QTRY_COMPARE(installed.size(), 1);
        QCOMPARE(all->state(), Updates::Available);
        QCOMPARE(all->error(), u"No space left"_s);
    }
};

QTEST_GUILESS_MAIN(UpdatesTest)
#include "updatestest.moc"
