#include "systeminfo.h"

#include <KConfig>
#include <KConfigGroup>
#include <KCoreAddons>
#include <KFormat>
#include <KLocalizedString>
#include <KOSRelease>
#include <KSharedConfig>
#include <KUser>
#include <QClipboard>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QNetworkInformation>
#include <QOffscreenSurface>
#include <QOpenGLContext>
#include <QOpenGLFunctions>
#include <QStandardPaths>
#include <QSysInfo>
#include <QThread>

using namespace Qt::StringLiterals;

namespace
{
/** Value of the first "key : value" line of a file such as those in /proc. */
QString readField(const QString &path, QByteArrayView key)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    // Files in /proc have no size, so atEnd() cannot be trusted until something is read.
    for (QByteArray line = file.readLine(); !line.isEmpty(); line = file.readLine()) {
        const qsizetype colon = line.indexOf(':');
        if (colon > 0 && QByteArrayView(line).first(colon).trimmed() == key) {
            return QString::fromUtf8(line.sliced(colon + 1).trimmed());
        }
    }
    return {};
}

QString readLine(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readLine().trimmed()) : QString();
}

QString processor()
{
    const QString model = readField(u"/proc/cpuinfo"_s, "model name");
    const QString name = model.isEmpty() ? QSysInfo::currentCpuArchitecture() : model;
    return i18ncp("@info processor name and number of threads", "%2 (%1 thread)", "%2 (%1 threads)", QThread::idealThreadCount(), name);
}

QString memory()
{
    // In kB.
    const QString total = readField(u"/proc/meminfo"_s, "MemTotal").section(u' ', 0, 0);
    return total.isEmpty() ? QString() : KFormat().formatByteSize(total.toDouble() * 1024, 1);
}

/** The one Plasma draws with, which is not always the only one. */
QString graphics()
{
    QOffscreenSurface surface;
    surface.create();
    QOpenGLContext context;
    if (!context.create() || !context.makeCurrent(&surface)) {
        return {};
    }
    const QString renderer = QString::fromLatin1(reinterpret_cast<const char *>(context.functions()->glGetString(GL_RENDERER)));
    context.doneCurrent();
    // What follows the slash or the parenthesis are details of the driver.
    return renderer.section(u'/', 0, 0).section(u" ("_s, 0, 0).trimmed();
}

/** Plasma has no API for this; the Info Center reads it from the same place. */
QString plasmaVersion()
{
    const QString session = QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"wayland-sessions/plasma.desktop"_s);
    if (session.isEmpty()) {
        return {};
    }
    return KConfig(session, KConfig::SimpleConfig).group(u"Desktop Entry"_s).readEntry("X-KDE-PluginInfo-Version");
}

void add(QVariantList &specs, const QString &label, const QString &value)
{
    if (!value.isEmpty()) {
        specs.append(QVariantMap{{u"label"_s, label}, {u"value"_s, value}});
    }
}
}

SystemInfo::SystemInfo(QObject *parent)
    : QObject(parent)
{
    if (QNetworkInformation::loadBackendByFeatures(QNetworkInformation::Feature::Reachability)) {
        connect(QNetworkInformation::instance(), &QNetworkInformation::reachabilityChanged, this, &SystemInfo::networkChanged);
    }
}

SystemInfo::Network SystemInfo::network() const
{
    const QNetworkInformation *information = QNetworkInformation::instance();
    if (!information || information->reachability() == QNetworkInformation::Reachability::Unknown) {
        return UnknownNetwork;
    }
    return information->reachability() == QNetworkInformation::Reachability::Disconnected ? Offline : Online;
}

QString SystemInfo::userName() const
{
    const KUser user;
    const QString fullName = user.property(KUser::FullName).toString();
    return fullName.isEmpty() ? user.loginName() : fullName;
}

QUrl SystemInfo::avatar() const
{
    const QString path = KUser().faceIconPath();
    return path.isEmpty() ? QUrl() : QUrl::fromLocalFile(path);
}

QString SystemInfo::hostName() const
{
    return QSysInfo::machineHostName();
}

QString SystemInfo::model() const
{
    const QString vendor = readLine(u"/sys/class/dmi/id/sys_vendor"_s);
    const QString product = readLine(u"/sys/class/dmi/id/product_name"_s);
    // What motherboards sold on their own say.
    const auto isFilledIn = [](const QString &text) {
        return !text.isEmpty() && !text.contains("To Be Filled"_L1, Qt::CaseInsensitive) && !text.contains("System manufacturer"_L1, Qt::CaseInsensitive)
            && !text.contains("System Product Name"_L1, Qt::CaseInsensitive);
    };
    if (!isFilledIn(product)) {
        return {};
    }
    return isFilledIn(vendor) ? i18nc("@info computer, %1 is the vendor and %2 the model", "%1 %2", vendor, product) : product;
}

QString SystemInfo::osName() const
{
    return KOSRelease().prettyName();
}

QString SystemInfo::osLogo() const
{
    const QString logo = KOSRelease().logo();
    return logo.isEmpty() ? QStringLiteral("computer") : logo;
}

QVariantList SystemInfo::deviceSpecs() const
{
    QVariantList specs;
    add(specs, i18nc("@label", "Device name"), hostName());
    add(specs, i18nc("@label computer", "Model"), model());
    add(specs, i18nc("@label", "Processor"), processor());
    add(specs, i18nc("@label", "Installed RAM"), memory());
    add(specs, i18nc("@label", "Graphics card"), graphics());
    add(specs, i18nc("@label", "Architecture"), QSysInfo::currentCpuArchitecture());
    return specs;
}

QVariantList SystemInfo::softwareSpecs() const
{
    QVariantList specs;
    add(specs, i18nc("@label", "Operating system"), osName());
    add(specs, i18nc("@label", "KDE Plasma version"), plasmaVersion());
    add(specs, i18nc("@label", "KDE Frameworks version"), KCoreAddons::versionString());
    add(specs, i18nc("@label", "Qt version"), QString::fromLatin1(qVersion()));
    add(specs, i18nc("@label", "Kernel version"), QSysInfo::kernelVersion());
    add(specs, i18nc("@label X11 or Wayland", "Graphics platform"), QGuiApplication::platformName() == "xcb"_L1 ? u"X11"_s : u"Wayland"_s);
    return specs;
}

namespace
{
QUrl pictureOf(const QString &path, bool dark)
{
    const QFileInfo file(path);
    if (file.isFile()) {
        return QUrl::fromLocalFile(path);
    }
    // Plasma's own wallpapers are folders with the same picture in several sizes.
    const QStringList folders = dark ? QStringList{u"images_dark"_s, u"images"_s} : QStringList{u"images"_s};
    for (const QString &folder : folders) {
        const auto pictures = QDir(path + u"/contents/"_s + folder).entryInfoList(QDir::Files, QDir::Size | QDir::Reversed);
        if (file.isDir() && !pictures.isEmpty()) {
            return QUrl::fromLocalFile(pictures.first().filePath());
        }
    }
    return {};
}
}

QUrl SystemInfo::wallpaper(bool dark) const
{
    // Written by plasmashell. There may be several containments: panels, other screens or
    // other activities. The first desktop with a picture will do for a thumbnail.
    const KConfig config(u"plasma-org.kde.plasma.desktop-appletsrc"_s, KConfig::SimpleConfig);
    const KConfigGroup containments = config.group(u"Containments"_s);
    const auto ids = containments.groupList();
    for (const QString &id : ids) {
        const QString image = containments.group(id).group(u"Wallpaper"_s).group(u"org.kde.image"_s).group(u"General"_s).readEntry("Image");
        const QUrl picture = pictureOf(image.startsWith("file:"_L1) ? QUrl(image).toLocalFile() : image, dark);
        if (!picture.isEmpty()) {
            return picture;
        }
    }
    // Never changed: the one of the global theme.
    const QString theme = KSharedConfig::openConfig(u"kdeglobals"_s)->group(u"KDE"_s).readEntry("LookAndFeelPackage", u"org.kde.breeze.desktop"_s);
    const QString defaults = QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"plasma/look-and-feel/"_s + theme + u"/contents/defaults"_s);
    const QString name = KConfig(defaults, KConfig::SimpleConfig).group(u"Wallpaper"_s).readEntry("Image");
    if (defaults.isEmpty() || name.isEmpty()) {
        return {};
    }
    return pictureOf(QStandardPaths::locate(QStandardPaths::GenericDataLocation, u"wallpapers/"_s + name, QStandardPaths::LocateDirectory), dark);
}

void SystemInfo::copy(const QString &text) const
{
    QGuiApplication::clipboard()->setText(text);
}
