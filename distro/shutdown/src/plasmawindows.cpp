#include "plasmawindows.h"

#include "qwayland-plasma-window-management.h"

#include <KLocalizedString>

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QWaylandClientExtensionTemplate>

#include <wayland-client-core.h>

#include <algorithm>
#include <chrono>

using namespace Qt::StringLiterals;
using namespace std::chrono_literals;

namespace
{
/** Name of the program, which does not have to be that of its window. */
QString programOf(qint64 pid)
{
    const QString program = QFileInfo(QFile::symLinkTarget(u"/proc/%1/exe"_s.arg(pid))).fileName();
    if (!program.isEmpty()) {
        return program;
    }
    QFile name(u"/proc/%1/comm"_s.arg(pid));
    return name.open(QFile::ReadOnly) ? QString::fromUtf8(name.readAll().trimmed()) : QString();
}

/** The process that a “not responding” warning of KWin is about. */
qint64 warnedAbout(qint64 pid)
{
    QFile file(u"/proc/%1/cmdline"_s.arg(pid));
    if (!file.open(QFile::ReadOnly)) {
        return 0;
    }
    const QList<QByteArray> arguments = file.readAll().split('\0');
    return arguments.value(arguments.indexOf("--pid") + 1).toLongLong();
}
}

class PlasmaWindow : public QObject, public QtWayland::org_kde_plasma_window
{
    Q_OBJECT
public:
    PlasmaWindow(const QString &uuid, ::org_kde_plasma_window *window)
        : org_kde_plasma_window(window)
    {
        data.id = uuid;
    }
    ~PlasmaWindow() override
    {
        destroy();
    }

    Window data;
    bool known = false; ///< all that there is to know has arrived
    bool minimized = false;
    bool ofTheDesktop = false;
    bool hangs = false;

Q_SIGNALS:
    void changed();
    void gone();

protected:
    void org_kde_plasma_window_title_changed(const QString &title) override
    {
        // KWin says it there as soon as it knows, and nowhere else.
        const QString suffix = ' '_L1 + i18ndc("kwin", "Application is not responding, appended to window title", "(Not Responding)");
        hangs = title.endsWith(suffix);
        data.title = hangs ? title.chopped(suffix.size()) : title;
        Q_EMIT changed();
    }
    void org_kde_plasma_window_app_id_changed(const QString &application) override
    {
        data.application = application;
        Q_EMIT changed();
    }
    void org_kde_plasma_window_pid_changed(uint32_t pid) override
    {
        data.pid = pid;
        const QString program = programOf(pid);
        // They go with the session, and nobody has any work in them.
        static const QStringList desktop{
            u"plasmashell"_s,
            u"kwin_wayland"_s,
            u"krunner"_s,
            u"kded6"_s,
            u"ksmserver"_s,
            u"polkit-kde-authentication-agent-1"_s,
        };
        ofTheDesktop = pid == QCoreApplication::applicationPid() || desktop.contains(program);
        data.notResponding = program == "kwin_killer_helper"_L1 ? warnedAbout(pid) : 0;
        Q_EMIT changed();
    }
    void org_kde_plasma_window_parent_window(::org_kde_plasma_window *parent) override
    {
        const auto window = parent ? static_cast<PlasmaWindow *>(org_kde_plasma_window::fromObject(parent)) : nullptr;
        data.parent = window ? window->data.id : QString();
        Q_EMIT changed();
    }
    void org_kde_plasma_window_state_changed(uint32_t flags) override
    {
        minimized = flags & QtWayland::org_kde_plasma_window_management::state_minimized;
    }
    void org_kde_plasma_window_initial_state() override
    {
        known = true;
        Q_EMIT changed();
    }
    void org_kde_plasma_window_unmapped() override
    {
        Q_EMIT gone();
    }
};

class PlasmaWindowManagement : public QWaylandClientExtensionTemplate<PlasmaWindowManagement>, public QtWayland::org_kde_plasma_window_management
{
    Q_OBJECT
public:
    // Of what is used here, the last to arrive were the identifiers of the windows, in 13.
    PlasmaWindowManagement()
        : QWaylandClientExtensionTemplate(16)
    {
        initialize();
    }
    ~PlasmaWindowManagement() override
    {
        if (isActive()) {
            wl_proxy_destroy(reinterpret_cast<wl_proxy *>(object()));
        }
    }

Q_SIGNALS:
    void opened(PlasmaWindow *window);

protected:
    void org_kde_plasma_window_management_window_with_uuid(uint32_t, const QString &uuid) override
    {
        Q_EMIT opened(new PlasmaWindow(uuid, get_window_by_uuid(uuid)));
    }
};

PlasmaWindows::PlasmaWindows(QObject *parent)
    : Windows(parent)
{
    if (!QGuiApplication::platformName().startsWith("wayland"_L1)) {
        return;
    }
    // A window tells everything about itself one thing at a time.
    m_delay.setSingleShot(true);
    m_delay.setInterval(30ms);
    connect(&m_delay, &QTimer::timeout, this, &Windows::changed);
    m_management = std::make_unique<PlasmaWindowManagement>();
    connect(m_management.get(), &PlasmaWindowManagement::opened, this, [this](PlasmaWindow *window) {
        m_windows.emplace_back(window);
        connect(window, &PlasmaWindow::changed, this, [this] {
            m_delay.start();
        });
        connect(window, &PlasmaWindow::gone, this, [this, window] {
            const auto found = std::ranges::find(m_windows, window, &std::unique_ptr<PlasmaWindow>::get);
            if (found != m_windows.end()) {
                found->release()->deleteLater();
                m_windows.erase(found);
                m_delay.start();
            }
        });
    });
    // First which ones there are, and then what they are like: whoever asks right away has to find them.
    if (const auto native = qGuiApp->nativeInterface<QNativeInterface::QWaylandApplication>()) {
        wl_display_roundtrip(native->display());
        wl_display_roundtrip(native->display());
    }
}

PlasmaWindows::~PlasmaWindows() = default;

bool PlasmaWindows::isAvailable() const
{
    return m_management && m_management->isActive();
}

QList<Window> PlasmaWindows::list() const
{
    QList<Window> windows;
    for (const auto &window : m_windows) {
        if (window->known && !window->ofTheDesktop) {
            windows << window->data;
            if (window->hangs) {
                windows.last().notResponding = window->data.pid;
            }
        }
    }
    return windows;
}

PlasmaWindow *PlasmaWindows::find(const QString &id) const
{
    const auto found = std::ranges::find_if(m_windows, [&id](const auto &window) {
        return window->data.id == id;
    });
    return found == m_windows.end() ? nullptr : found->get();
}

void PlasmaWindows::close(const QString &id)
{
    if (PlasmaWindow *window = find(id)) {
        window->close();
    }
}

void PlasmaWindows::activate(const QString &id)
{
    if (PlasmaWindow *window = find(id)) {
        using Management = QtWayland::org_kde_plasma_window_management;
        if (window->minimized) {
            window->set_state(Management::state_minimized, 0);
        }
        window->set_state(Management::state_active, Management::state_active);
    }
}

#include "plasmawindows.moc"
