#include "apps.h"

#include <KService>

#include <QFile>
#include <QFileInfo>
#include <QPointer>
#include <QRegularExpression>

#include <algorithm>
#include <csignal>
#include <sys/syscall.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

struct Apps::App {
    qint64 pid = 0;
    int handle = -1; ///< of the process: a number can be of another one later, and this cannot
    QString application;
    QString name;
    QString icon;
    QList<Window> windows; ///< dialogs too
    Saver::Places unsaved;
    State state = Closing;
    bool known = false; ///< whether it has changes that are not saved has been looked at
    bool asked = false;
    bool waited = false; ///< since it was asked
    bool saving = false;
    bool ending = false;
    bool notResponding = false;
    int turn = 0; ///< which of the times that it has been asked is being waited for

    App() = default;
    Q_DISABLE_COPY_MOVE(App)
    ~App()
    {
        if (handle >= 0) {
            ::close(handle);
        }
    }

    bool isAsking() const
    {
        return std::ranges::any_of(windows, [](const Window &window) {
            return !window.parent.isEmpty();
        });
    }
    void signal(int number) const
    {
        if (handle >= 0) {
            syscall(SYS_pidfd_send_signal, handle, number, nullptr, 0);
        }
    }
    QString title() const
    {
        for (const Window &window : windows) {
            if (window.parent.isEmpty() && !window.title.isEmpty()) {
                // “Report.txt * — KWrite”: its name is already said, and that it has changes too.
                static const QRegularExpression ending(u"( \\*)?( [—–-] [^—–-]+)?$"_s);
                const QRegularExpressionMatch match = ending.match(window.title);
                const bool isName = match.captured(2).mid(3).compare(name, Qt::CaseInsensitive) == 0;
                return match.hasMatch() && (isName || match.captured(2).isEmpty()) ? window.title.first(match.capturedStart()) : window.title;
            }
        }
        return {};
    }
};

Apps::Apps(Windows *windows, const QDBusConnection &bus, QObject *parent)
    : QAbstractListModel(parent)
    , m_windows(windows)
    , m_saver(new Saver(bus, this))
{
    connect(windows, &Windows::changed, this, &Apps::read);
}

Apps::~Apps() = default;

int Apps::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

int Apps::count() const
{
    return int(m_apps.size());
}

int Apps::savable() const
{
    return m_savable;
}

QHash<int, QByteArray> Apps::roleNames() const
{
    return {{NameRole, "name"}, {TitleRole, "title"}, {IconRole, "icon"}, {StateRole, "status"}, {SavableRole, "savable"}, {PidRole, "pid"}};
}

QVariant Apps::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const App &app = *m_apps[index.row()];
    switch (role) {
    case NameRole:
        return app.name;
    case TitleRole:
        return app.title();
    case IconRole:
        return app.icon;
    case StateRole:
        return app.state;
    case SavableRole:
        return !app.unsaved.isEmpty() && !app.isAsking();
    case PidRole:
        return app.pid;
    }
    return {};
}

Apps::App *Apps::find(qint64 pid) const
{
    const auto found = std::ranges::find(m_apps, pid, [](const auto &app) {
        return app->pid;
    });
    return found == m_apps.end() ? nullptr : found->get();
}

bool Apps::contains(qint64 pid) const
{
    return find(pid);
}

QString Apps::nameOf(qint64 pid) const
{
    const App *app = find(pid);
    return app ? app->name : QString();
}

void Apps::begin()
{
    m_asking = true;
    read();
}

void Apps::stop()
{
    m_asking = false;
    if (!m_apps.empty()) {
        beginResetModel();
        m_apps.clear();
        endResetModel();
        m_savable = 0;
        Q_EMIT countChanged();
        Q_EMIT savableChanged();
    }
}

void Apps::read()
{
    if (!m_asking) {
        return;
    }
    QHash<QString, Window> all;
    const QList<Window> list = m_windows->list();
    for (const Window &window : list) {
        all.insert(window.id, window);
    }
    // A dialog goes with its application, also if it is of another process, as those that choose a file for a Flatpak.
    QList<qint64> order;
    QHash<qint64, QList<Window>> windows;
    QSet<qint64> notResponding;
    for (const Window &window : list) {
        if (window.notResponding) {
            notResponding << window.notResponding;
            if (window.notResponding != window.pid) {
                continue;
            }
        }
        Window top = window;
        for (int i = 0; i < 20 && all.contains(top.parent); ++i) {
            top = all.value(top.parent);
        }
        if (top.pid <= 1) {
            continue;
        }
        if (!windows.contains(top.pid)) {
            order << top.pid;
        }
        windows[top.pid] << window;
    }

    const int before = count();
    for (int row = count() - 1; row >= 0; --row) {
        if (!windows.contains(m_apps[row]->pid)) {
            beginRemoveRows({}, row, row);
            m_apps.erase(m_apps.begin() + row);
            endRemoveRows();
        }
    }
    for (const qint64 pid : std::as_const(order)) {
        App *app = find(pid);
        if (!app) {
            auto made = std::make_unique<App>();
            made->pid = pid;
            made->handle = int(syscall(SYS_pidfd_open, pid_t(pid), 0));
            for (const Window &window : std::as_const(windows[pid])) {
                if (window.pid == pid && !window.application.isEmpty()) {
                    made->application = window.application;
                    break;
                }
            }
            if (const KService::Ptr service = KService::serviceByDesktopName(made->application)) {
                made->name = service->name();
                made->icon = service->icon();
            } else {
                QFile name(u"/proc/%1/comm"_s.arg(pid));
                made->name = made->application;
                if (made->name.isEmpty() && name.open(QFile::ReadOnly)) {
                    made->name = QString::fromUtf8(name.readAll().trimmed());
                }
                made->icon = made->application;
            }
            app = made.get();
            beginInsertRows({}, count(), count());
            m_apps.push_back(std::move(made));
            endInsertRows();
        }
        // One that opens another window when it is closed has to be asked again, but not if it is a dialog.
        const QList<Window> old = std::exchange(app->windows, windows.value(pid));
        app->notResponding = notResponding.contains(pid);
        if (app->asked && !app->ending) {
            for (const Window &window : std::as_const(app->windows)) {
                const bool isNew = std::ranges::none_of(old, [&window](const Window &one) {
                    return one.id == window.id;
                });
                if (isNew && window.parent.isEmpty() && window.pid == pid) {
                    app->waited = false;
                    ask(*app);
                    break;
                }
            }
        }
        if (!app->known) {
            look(*app);
        }
        update(*app);
    }
    if (count() != before) {
        Q_EMIT countChanged();
    }
}

void Apps::look(App &app)
{
    app.known = true;
    m_saver->unsaved(app.pid, app.application, [this, guard = QPointer<Apps>(this), pid = app.pid](const Saver::Places &places) {
        App *app = guard ? find(pid) : nullptr;
        if (!app || app->asked || app->ending) {
            return;
        }
        app->unsaved = places;
        if (places.isEmpty()) {
            ask(*app);
        }
        update(*app);
    });
}

void Apps::again()
{
    for (const auto &app : m_apps) {
        // One with a dialog has already been asked, and is waiting for an answer.
        if (!app->ending && !app->saving && !app->isAsking()) {
            app->asked = false;
            app->waited = false;
            ++app->turn;
            look(*app);
            update(*app);
        }
    }
}

void Apps::update(App &app)
{
    app.state = app.ending       ? Ending
        : app.notResponding      ? NotResponding
        : app.isAsking()         ? Asking
        : app.saving             ? Saving
        : app.waited             ? Open
        : app.asked              ? Closing
        : !app.unsaved.isEmpty() ? Unsaved
                                 : Closing;
    const auto found = std::ranges::find(m_apps, &app, &std::unique_ptr<App>::get);
    const QModelIndex row = index(int(found - m_apps.begin()));
    Q_EMIT dataChanged(row, row);

    const int savable = int(std::ranges::count_if(m_apps, [](const auto &app) {
        return !app->unsaved.isEmpty() && !app->isAsking() && !app->saving && !app->ending;
    }));
    if (savable != m_savable) {
        m_savable = savable;
        Q_EMIT savableChanged();
    }
}

void Apps::ask(App &app)
{
    app.asked = true;
    app.waited = false;
    for (const Window &window : std::as_const(app.windows)) {
        if (window.parent.isEmpty()) {
            m_windows->close(window.id);
        }
    }
    QTimer::singleShot(patience, this, [this, pid = app.pid, turn = ++app.turn] {
        App *app = find(pid);
        if (app && app->turn == turn) {
            app->waited = true;
            update(*app);
        }
    });
}

void Apps::close(qint64 pid)
{
    if (App *app = find(pid)) {
        ask(*app);
        update(*app);
    }
}

void Apps::save(qint64 pid)
{
    App *app = find(pid);
    if (!app || app->unsaved.isEmpty() || app->saving) {
        return;
    }
    app->saving = true;
    update(*app);
    m_saver->save(app->unsaved, [this, guard = QPointer<Apps>(this), pid](bool saved) {
        App *app = guard ? find(pid) : nullptr;
        if (!app || app->ending) {
            return;
        }
        app->saving = false;
        if (saved) {
            app->unsaved.clear();
            ask(*app);
        }
        update(*app);
        if (!saved) {
            Q_EMIT needsUser(pid);
        }
    });
}

void Apps::saveAll()
{
    QList<qint64> pids;
    for (const auto &app : m_apps) {
        if (!app->unsaved.isEmpty() && !app->isAsking()) {
            pids << app->pid;
        }
    }
    for (const qint64 pid : std::as_const(pids)) {
        save(pid);
    }
}

void Apps::end(qint64 pid)
{
    App *app = find(pid);
    if (!app || app->ending) {
        return;
    }
    app->ending = true;
    app->signal(SIGTERM);
    // One that is stopped does not even receive it until it goes on.
    app->signal(SIGCONT);
    update(*app);
    QTimer::singleShot(mercy, this, [this, pid] {
        if (App *app = find(pid); app && app->ending) {
            app->signal(SIGKILL);
        }
    });
}

void Apps::endAll()
{
    for (const auto &app : m_apps) {
        end(app->pid);
    }
}

void Apps::activate(qint64 pid)
{
    const App *app = find(pid);
    if (!app || app->windows.isEmpty()) {
        return;
    }
    const auto dialog = std::find_if(app->windows.crbegin(), app->windows.crend(), [](const Window &window) {
        return !window.parent.isEmpty();
    });
    m_windows->activate(dialog == app->windows.crend() ? app->windows.first().id : dialog->id);
}
