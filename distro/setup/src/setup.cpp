#include "setup.h"

#include "username.h"

#include <KConfig>
#include <KConfigGroup>
#include <KLocalizedString>
#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDir>
#include <QEvent>
#include <QFile>
#include <QJSEngine>
#include <QJsonArray>
#include <QJsonDocument>
#include <QLocale>
#include <QQmlEngine>
#include <QStandardPaths>
#include <QSysInfo>
#include <QTimeZone>

#include <clocale>

extern "C" int _nl_msg_cat_cntr; // of gettext

using namespace Qt::StringLiterals;

// What qt_add_qml_module writes. Nobody else mentions it, and the linker would leave it out of the static library.
extern void qml_register_types_org_merlos_setup();

namespace
{
[[gnu::used]] constexpr auto s_types = &qml_register_types_org_merlos_setup;

template<typename List>
QVariantList asVariants(const List &all)
{
    QVariantList list;
    for (const auto &one : all) {
        if constexpr (requires { one.layout; }) {
            list.append(QVariantMap{{u"id"_s, one.id()}, {u"name"_s, one.name}});
        } else {
            list.append(QVariantMap{{u"id"_s, one.id}, {u"name"_s, one.name}});
        }
    }
    return list;
}
Setup *s_instance = nullptr;
}

Setup::Setup(QObject *parent)
    : QObject(parent)
    , m_languages(Places::languages())
    , m_helper{u"/usr/bin/pkexec"_s, u"--disable-internal-agent"_s, u"/usr/libexec/merlos-setup-helper"_s}
{
    s_instance = this;
    m_protection = {
        {u"dns"_s, u"filtered"_s},
        {u"vpn"_s, QString()}, // it has terms to accept: it is never chosen for the person
        {u"terms"_s, false},
        {u"firewall"_s, hasFirewall() ? QVariant(true) : QVariant()},
        {u"audit"_s, true},
        {u"sensor"_s, true},
    };
    m_dark = KConfig(u"kdeglobals"_s).group(u"KDE"_s).readEntry("LookAndFeelPackage").contains(u"dark"_s);
    if (const QList<QUrl> all = avatars(); !all.isEmpty()) {
        m_avatar = all.first();
    }
    // The name of the image is that of every computer: it only tells one apart if somebody has changed it.
    m_hostName = QSysInfo::machineHostName().section(u'.', 0, 0);
    if (static const QStringList generic{u"localhost"_s, u"fedora"_s, u"merlos"_s}; m_hostName.isEmpty() || generic.contains(m_hostName)) {
        m_hostName = u"merlos-pc"_s;
    }
    setLanguage(Places::closestLanguage(QLocale::system().name(), m_languages));
    readScale();
}

Setup::~Setup()
{
    s_instance = nullptr;
}

Setup *Setup::create(QQmlEngine *engine, QJSEngine *)
{
    // The texts on screen change with the language.
    connect(instance(), &Setup::languageChanged, engine, &QQmlEngine::retranslate);
    QJSEngine::setObjectOwnership(instance(), QJSEngine::CppOwnership);
    return instance();
}

Setup *Setup::instance()
{
    return s_instance ? s_instance : new Setup(QCoreApplication::instance());
}

bool Setup::isReal()
{
    return qgetenv("USER") == "plasma-setup";
}

// --- What there is to choose from

QVariantList Setup::languages() const
{
    return asVariants(m_languages);
}

QVariantList Setup::territories() const
{
    return asVariants(Places::territories(m_language));
}

QVariantList Setup::timeZones() const
{
    return asVariants(Places::timeZones(m_territory));
}

QVariantList Setup::keyboards() const
{
    return asVariants(m_keyboards);
}

QList<QUrl> Setup::avatars() const
{
    // The blackbird goes first: it is the one that whoever does not choose gets.
    QList<QUrl> all;
    const QString folder = QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"plasma/avatars/MerlOS"_s, QStandardPaths::LocateDirectory);
    const auto files = QDir(folder).entryInfoList({u"*.png"_s}, QDir::Files, QDir::Name);
    for (const QFileInfo &file : files) {
        const QUrl url = QUrl::fromLocalFile(file.filePath());
        file.baseName() == u"Blackbird" ? all.prepend(url) : all.append(url);
    }
    return all;
}

QVariantList Setup::wallpapers() const
{
    QVariantList all;
    const QString root = u"/usr/share/wallpapers/"_s;
    const auto folders = QDir(root).entryList({u"PlasmaCenter"_s, u"Merlon*"_s}, QDir::Dirs, QDir::Name);
    for (const QString &folder : folders) {
        QFile file(root + folder + u"/metadata.json"_s);
        if (!file.open(QIODevice::ReadOnly)) {
            continue;
        }
        const QJsonObject plugin = QJsonDocument::fromJson(file.readAll())[u"KPlugin"_s].toObject();
        const auto picture = [&](const QString &kind) {
            const auto found = QDir(root + folder + u"/contents/"_s + kind).entryInfoList(QDir::Files, QDir::Name);
            return found.isEmpty() ? QUrl() : QUrl::fromLocalFile(found.last().filePath());
        };
        const QUrl light = picture(u"images"_s), dark = picture(u"images_dark"_s);
        const QVariantMap one{
            {u"id"_s, folder},
            {u"name"_s, plugin[u"Name"_s].toString(folder)},
            {u"light"_s, light},
            {u"dark"_s, dark.isEmpty() ? light : dark},
        };
        // That one is always the one by default.
        folder == u"PlasmaCenter" ? all.prepend(one) : all.append(one);
    }
    return all;
}

bool Setup::protects() const
{
    return QFile::exists(u"/usr/libexec/aegis-admin"_s) && !QStandardPaths::findExecutable(u"aegisctl"_s).isEmpty();
}

bool Setup::hasFirewall() const
{
    return !QStandardPaths::findExecutable(u"opensnitchd"_s).isEmpty();
}

bool Setup::hasWarp() const
{
    return !QStandardPaths::findExecutable(u"wgcf"_s).isEmpty();
}

QStringList Setup::builtIn() const
{
    // Where each one is set, in the packages of Security and in the image: what is not there is not told.
    const auto says = [](const QString &path, const QByteArray &line) {
        QFile file(path);
        return file.open(QIODevice::ReadOnly) && file.readAll().split('\n').contains(line);
    };
    const QList<std::pair<QString, bool>> all{
        {u"system"_s, QFile::exists(u"/run/ostree-booted"_s)},
        {u"kernel"_s, says(u"/etc/sysctl.d/99-aegis-hardening.conf"_s, "kernel.yama.ptrace_scope = 2")},
        {u"dumps"_s, says(u"/etc/systemd/coredump.conf.d/99-aegis-coredump.conf"_s, "Storage=none")},
        {u"wifi"_s, says(u"/etc/NetworkManager/conf.d/99-aegis-mac-randomization.conf"_s, "wifi.cloned-mac-address=stable")},
        {u"clipboard"_s, QFile::exists(u"/etc/skel/.config/aegis/privacy.toml"_s)},
        {u"updates"_s, says(u"/etc/rpm-ostreed.conf"_s, "AutomaticUpdatePolicy=stage")},
    };
    QStringList names;
    for (const auto &[name, here] : all) {
        if (here) {
            names << name;
        }
    }
    return names;
}

// --- What is chosen

void Setup::setLanguage(const QString &language)
{
    if (language == m_language) {
        return;
    }
    m_language = language;
    const QLocale locale(language);
    const QByteArray name = locale.name().toUtf8() + ".UTF-8";
    qputenv("LANGUAGE", language.toUtf8());
    qputenv("LANG", name);
    // gettext does not translate anything in the "C" locale, whatever LANGUAGE says.
    if (!std::setlocale(LC_MESSAGES, name.constData())) {
        std::setlocale(LC_MESSAGES, "en_US.UTF-8");
    }
    // Or it would go on with what it had already looked up, as its manual says.
    ++_nl_msg_cat_cntr;
    QLocale::setDefault(locale);
    for (const auto type : {QEvent::LocaleChange, QEvent::LanguageChange}) {
        QEvent event(type);
        QCoreApplication::sendEvent(QCoreApplication::instance(), &event);
    }
    m_keyboards = Keyboards::all();
    setTerritory(Places::territoryOf(language));
    Q_EMIT languageChanged();
}

void Setup::setTerritory(const QString &territory)
{
    if (territory == m_territory) {
        return;
    }
    m_territory = territory;
    if (const auto zones = Places::timeZones(territory); !zones.isEmpty()) {
        m_timeZone = zones.first().id;
    }
    const QString usual = Keyboards::usual(territory, m_language.section(u'_', 0, 0));
    if (std::ranges::any_of(m_keyboards, [&usual](const Keyboards::Keyboard &one) {
            return one.id() == usual;
        })) {
        setKeyboard(usual);
    } else if (m_keyboard.isEmpty()) {
        setKeyboard(u"us"_s);
    }
    Q_EMIT territoryChanged();
    Q_EMIT timeZoneChanged();
}

void Setup::setKeyboard(const QString &keyboard)
{
    if (keyboard == m_keyboard) {
        return;
    }
    m_keyboard = keyboard;
    if (isReal()) {
        // From now on in this session: the password has to be written with the keyboard that it will be asked with.
        KConfig config(u"kxkbrc"_s, KConfig::NoGlobals);
        KConfigGroup layout = config.group(u"Layout"_s);
        layout.writeEntry("Use", true, KConfig::Notify);
        layout.writeEntry("LayoutList", keyboard.section(u'/', 0, 0), KConfig::Notify);
        layout.writeEntry("VariantList", keyboard.section(u'/', 1), KConfig::Notify);
        config.sync();
    }
    Q_EMIT keyboardChanged();
}

void Setup::setDark(bool dark)
{
    if (dark == m_dark) {
        return;
    }
    m_dark = dark;
    if (isReal()) {
        const KConfigGroup themes = KConfig(u"kdeglobals"_s).group(u"KDE"_s);
        const QString theme = themes.readEntry(dark ? "DefaultDarkLookAndFeel" : "DefaultLightLookAndFeel");
        QProcess::startDetached(u"plasma-apply-lookandfeel"_s, {u"--apply"_s, theme});
    }
    Q_EMIT lookChanged();
}

void Setup::setAccent(const QString &accent)
{
    if (accent != m_accent) {
        m_accent = accent;
        Q_EMIT lookChanged();
    }
}

void Setup::readScale()
{
    if (!isReal()) {
        m_scale = 100;
        return;
    }
    auto *process = new QProcess(this);
    connect(process, &QProcess::finished, this, [this, process] {
        process->deleteLater();
        const QJsonArray outputs = QJsonDocument::fromJson(process->readAllStandardOutput())[u"outputs"_s].toArray();
        for (const QJsonValue &output : outputs) {
            if (output[u"enabled"_s].toBool() && (m_output.isEmpty() || output[u"priority"_s].toInt() == 1)) {
                m_output = output[u"name"_s].toString();
                m_scale = qRound(output[u"scale"_s].toDouble(1) * 100);
            }
        }
        Q_EMIT scaleChanged();
    });
    process->start(u"kscreen-doctor"_s, {u"--json"_s});
}

void Setup::setScale(int scale)
{
    if (scale == m_scale || scale < 100) {
        return;
    }
    m_scale = scale;
    if (isReal() && !m_output.isEmpty()) {
        QProcess::startDetached(u"kscreen-doctor"_s, {u"output.%1.scale.%2"_s.arg(m_output, QString::number(scale / 100.0))});
    }
    Q_EMIT scaleChanged();
}

QString Setup::userNameProblem(const QString &name) const
{
    switch (UserName::check(name)) {
    case UserName::Problem::None:
        return {};
    case UserName::Problem::Empty:
        return i18nc("@info", "Write a user name.");
    case UserName::Problem::TooLong:
        return i18nc("@info", "It can have up to 32 characters.");
    case UserName::Problem::BadStart:
        return i18nc("@info", "It has to start with a lowercase letter, without accents.");
    case UserName::Problem::BadCharacter:
        return i18nc("@info", "Use only lowercase letters without accents, numbers, hyphens and underscores.");
    case UserName::Problem::Taken:
        return i18nc("@info", "The system already uses that name. Choose another one.");
    }
    return {};
}

QString Setup::suggestUserName(const QString &fullName) const
{
    return UserName::suggest(fullName);
}

bool Setup::isHostName(const QString &name) const
{
    return UserName::isHostName(name);
}

// --- What is done with it

QJsonObject Setup::request() const
{
    const bool all = protects();
    return {
        {u"locale"_s, QJsonArray::fromStringList(Places::locale(m_language, m_territory))},
        {u"language"_s, m_language},
        {u"keyboard"_s, QJsonObject{{u"layout"_s, m_keyboard.section(u'/', 0, 0)}, {u"variant"_s, m_keyboard.section(u'/', 1)}}},
        {u"timeZone"_s, m_timeZone},
        {u"hostName"_s, m_hostName},
        {u"account"_s,
         QJsonObject{
             {u"name"_s, m_userName},
             {u"fullName"_s, m_fullName.trimmed()},
             {u"password"_s, m_password},
             {u"avatar"_s, m_avatar.toLocalFile()},
         }},
        {u"look"_s,
         QJsonObject{
             {u"dark"_s, m_dark},
             {u"accent"_s, m_accent},
             {u"wallpaper"_s, m_wallpaper},
         }},
        {u"protection"_s, all ? QJsonValue(QJsonObject::fromVariantMap(m_protection)) : QJsonValue()},
    };
}

void Setup::setHelper(const QStringList &command)
{
    m_helper = command;
}

void Setup::apply()
{
    if (m_process) {
        return;
    }
    m_state = u"working"_s;
    m_step.clear();
    m_error.clear();
    m_skipped.clear();
    m_turnedOn.clear();
    Q_EMIT stateChanged();
    m_process = new QProcess(this);
    m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
    connect(m_process, &QProcess::readyReadStandardOutput, this, &Setup::hear);
    connect(m_process, &QProcess::errorOccurred, this, [this](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            end(-1);
        }
    });
    connect(m_process, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        hear();
        end(status == QProcess::NormalExit ? code : -1);
    });
    m_process->start(m_helper.first(), m_helper.mid(1));
    m_process->write(QJsonDocument(request()).toJson(QJsonDocument::Compact));
    m_process->closeWriteChannel();
}

/** One line for each thing: {"step": …}, {"on": …}, {"skipped": …} or {"error": …}. */
void Setup::hear()
{
    while (m_process && m_process->canReadLine()) {
        const QJsonObject said = QJsonDocument::fromJson(m_process->readLine()).object();
        if (said.contains(u"step"_s)) {
            m_step = said[u"step"_s].toString();
        } else if (said.contains(u"on"_s)) {
            m_turnedOn.append(said[u"on"_s].toString());
        } else if (said.contains(u"skipped"_s)) {
            m_skipped.append(said[u"skipped"_s].toString());
        } else if (said.contains(u"error"_s)) {
            m_error = said[u"error"_s].toString();
        }
    }
    Q_EMIT stateChanged();
}

void Setup::end(int code)
{
    if (!m_process) {
        return;
    }
    m_process->deleteLater();
    m_process = nullptr;
    m_state = code == 0 ? u"done"_s : u"failed"_s;
    if (code == 0) {
        m_password.fill(u'\0');
        m_password.clear();
        Q_EMIT accountChanged();
    }
    Q_EMIT stateChanged();
}

void Setup::again()
{
    m_state.clear();
    Q_EMIT stateChanged();
}

void Setup::leave()
{
    if (isReal()) {
        auto call = QDBusMessage::createMethodCall(u"org.kde.Shutdown"_s, u"/Shutdown"_s, u"org.kde.Shutdown"_s, u"logout"_s);
        // Wait for the call to be delivered before exiting: NoBlock can drop it when the process tears down.
        const QDBusMessage reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 5000);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            auto stop = QDBusMessage::createMethodCall(u"org.freedesktop.systemd1"_s,
                                                       u"/org/freedesktop/systemd1"_s,
                                                       u"org.freedesktop.systemd1.Manager"_s,
                                                       u"StopUnit"_s);
            stop << u"graphical-session.target"_s << u"fail"_s;
            QDBusConnection::sessionBus().call(stop, QDBus::Block, 5000);
        }
    }
    QCoreApplication::exit(0);
}

void Setup::useClassic()
{
    // merlos-setup-session opens it when this one ends with anything other than 0.
    QCoreApplication::exit(3);
}

void Setup::power(const QString &how)
{
    if (isReal() && (how == u"poweroff" || how == u"reboot")) {
        QProcess::startDetached(u"systemctl"_s, {how});
    }
}
