#include "mainwindow.h"

#include "modulecatalog.h"
#include "modulepage.h"
#include "navigator.h"
#include "skinstyle.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QQuickWidget>
#include <QShortcut>
#include <QStackedWidget>

namespace
{
constexpr int s_sidebarWidth = 300;

QQuickWidget *createView(QQmlEngine *engine, const char *component, QWidget *parent)
{
    auto view = new QQuickWidget(engine, parent);
    view->setResizeMode(QQuickWidget::SizeRootObjectToView);
    view->loadFromModule("org.plasmacenter.ui", component);
    return view;
}
}

MainWindow::MainWindow(const ModuleCatalog *catalog, Navigator *navigator, QQmlEngine *engine, QWidget *parent)
    : QWidget(parent)
    , m_catalog(catalog)
    , m_navigator(navigator)
    , m_content(new QStackedWidget(this))
    , m_pages(createView(engine, "Pages", m_content))
    , m_modulePage(new ModulePage(engine, m_content))
{
    QQuickWidget *sidebar = createView(engine, "Sidebar", this);
    sidebar->setFixedWidth(s_sidebarWidth);

    m_content->addWidget(m_pages);
    m_content->addWidget(m_modulePage);

    auto layout = new QHBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(sidebar);
    layout->addWidget(m_content, 1);

    navigator->setLeaveGuard([this] {
        return m_modulePage->confirmLeave();
    });
    connect(navigator, &Navigator::locationChanged, this, &MainWindow::showLocation);
    connect(navigator, &Navigator::queryChanged, this, &MainWindow::showLocation);

    connect(m_modulePage, &ModulePage::subpagesChanged, navigator, &Navigator::setSubpages);
    connect(navigator, &Navigator::subpageRequested, m_modulePage, &ModulePage::openSubpage);

    auto back = new QShortcut(QKeySequence::Back, this);
    connect(back, &QShortcut::activated, navigator, &Navigator::back);

    setMinimumSize(860, 560);
    resize(1280, 820);
    showLocation();
}

void MainWindow::showLocation()
{
    const Module *module = m_catalog->find(m_navigator->module());
    if (!module) {
        m_modulePage->close();
    } else if (m_modulePage->moduleId() != module->id) {
        m_modulePage->open(*module);
    }
    // Search results cover an open module without closing it.
    const bool showModule = module && m_navigator->query().isEmpty();
    m_content->setCurrentWidget(showModule ? static_cast<QWidget *>(m_modulePage) : m_pages);
}

void MainWindow::changeEvent(QEvent *event)
{
    // Plasma replaces the application's style when the user chooses another one.
    if (event->type() == QEvent::StyleChange) {
        QMetaObject::invokeMethod(this, &SkinStyle::install, Qt::QueuedConnection);
    }
    QWidget::changeEvent(event);
}

void MainWindow::showEvent(QShowEvent *event)
{
    // Opened again while the application was still installing updates: its module was closed.
    showLocation();
    QWidget::showEvent(event);
}

void MainWindow::closeEvent(QCloseEvent *event)
{
    if (!m_modulePage->confirmLeave()) {
        event->ignore();
        return;
    }
    // Now rather than when the window is destroyed: by then the event loop has ended, and
    // what modules leave to be deleted later would outlive the application.
    m_modulePage->close();
    event->accept();
}
