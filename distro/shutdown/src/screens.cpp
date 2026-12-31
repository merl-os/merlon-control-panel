#include "screens.h"
#include "shutdown.h"

#include <KLocalizedQmlContext>
#include <LayerShellQt/Window>

#include <QGuiApplication>
#include <QQmlError>
#include <QQuickItem>
#include <QQuickView>
#include <QScreen>

using namespace Qt::StringLiterals;

Screens::Screens(Shutdown *shutdown, QObject *parent)
    : QObject(parent)
    , m_shutdown(shutdown)
{
    qmlRegisterUncreatableType<Apps>("org.merlos.shutdown.types", 1, 0, "Apps", u"There is only one"_s);
    qmlRegisterUncreatableType<Shutdown>("org.merlos.shutdown.types", 1, 0, "Shutdown", u"There is only one"_s);
    KLocalization::setupLocalizedContext(&m_engine);
    connect(shutdown, &Shutdown::changed, this, [this] {
        if (m_shutdown->view() != m_view) {
            show();
        }
    });
    const auto again = [this] {
        if (m_view != Shutdown::Hidden) {
            show();
        }
    };
    connect(qGuiApp, &QGuiApplication::screenAdded, this, again, Qt::QueuedConnection);
    connect(qGuiApp, &QGuiApplication::screenRemoved, this, again, Qt::QueuedConnection);
}

Screens::~Screens() = default;

void Screens::show()
{
    m_view = m_shutdown->view();
    // Not right away: it can be a button of theirs that has brought us here.
    for (auto &view : m_views) {
        view->hide();
        view.release()->deleteLater();
    }
    m_views.clear();
    QScreen *primary = QGuiApplication::primaryScreen();
    if (m_view == Shutdown::Hidden || !primary) {
        return;
    }
    bool shown = true;
    if (m_view == Shutdown::Visiting) {
        shown = add(u"VisitBar"_s, primary, true);
    } else {
        const QList<QScreen *> screens = QGuiApplication::screens();
        for (QScreen *screen : screens) {
            shown &= add(u"BlockersPage"_s, screen, screen == primary);
        }
    }
    if (!shown) {
        m_views.clear();
        QMetaObject::invokeMethod(m_shutdown, &Shutdown::giveUpShowing, Qt::QueuedConnection);
    }
}

bool Screens::add(const QString &page, QScreen *screen, bool main)
{
    using LayerShellQt::Window;
    const bool isBar = page == "VisitBar"_L1;
    auto view = std::make_unique<QQuickView>(&m_engine, nullptr);
    view->setScreen(screen);
    view->setColor(Qt::transparent);
    view->setTitle(u"merlos-shutdown"_s);
    view->setResizeMode(isBar ? QQuickView::SizeViewToRootObject : QQuickView::SizeRootObjectToView);
    if (QGuiApplication::platformName().startsWith("wayland"_L1)) {
        if (Window *layer = Window::get(view.get())) {
            layer->setScope(u"merlos-shutdown"_s);
            layer->setLayer(Window::LayerOverlay);
            layer->setScreen(screen);
            if (isBar) {
                layer->setAnchors(Window::AnchorTop);
                layer->setMargins({0, 12, 0, 0});
                layer->setKeyboardInteractivity(Window::KeyboardInteractivityOnDemand);
                layer->setActivateOnShow(false);
            } else {
                layer->setAnchors({Window::AnchorTop, Window::AnchorBottom, Window::AnchorLeft, Window::AnchorRight});
                layer->setExclusiveZone(-1);
                layer->setKeyboardInteractivity(main ? Window::KeyboardInteractivityExclusive : Window::KeyboardInteractivityNone);
            }
        }
    }
    QVariantMap properties{{u"shutdown"_s, QVariant::fromValue(m_shutdown)}};
    if (!isBar) {
        properties.insert(u"main"_s, main);
        view->resize(screen->size());
    }
    view->setInitialProperties(properties);
    view->loadFromModule("org.merlos.shutdown", page);
    if (view->status() != QQuickView::Ready) {
        qWarning() << "The page of what does not let the session end cannot be shown:" << view->errors();
        return false;
    }
    view->show();
    m_views.push_back(std::move(view));
    return true;
}
