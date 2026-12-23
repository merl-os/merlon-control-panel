#include "modulepage.h"

#include "formcards.h"
#include "modulecatalog.h"
#include "skin.h"

#include <KCModule>
#include <KCModuleLoader>
#include <KLocalizedQmlContext>
#include <KLocalizedString>
#include <KQuickConfigModule>
#include <QApplication>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QPushButton>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWidget>
#include <QScrollArea>
#include <QVBoxLayout>

using namespace std::chrono_literals;

namespace
{
std::shared_ptr<QQmlEngine> createModuleEngine()
{
    auto engine = std::make_shared<QQmlEngine>();
    // Modules translate their own QML, but not that of the libraries they use.
    KLocalization::setupLocalizedContext(engine.get());
    return engine;
}
}

ModulePage::ModulePage(QQmlEngine *uiEngine, QWidget *parent)
    : QWidget(parent)
    , m_skin(std::make_unique<Skin>())
    , m_skinnedEngine(createModuleEngine())
    , m_moduleLayout(new QVBoxLayout)
    , m_buttons(new QDialogButtonBox(QDialogButtonBox::RestoreDefaults | QDialogButtonBox::Reset | QDialogButtonBox::Apply))
{
    m_skinnedEngine->addUrlInterceptor(m_skin.get());

    auto header = new QQuickWidget(uiEngine, this);
    header->setResizeMode(QQuickWidget::SizeRootObjectToView);
    header->loadFromModule("org.plasmacenter.ui", "ModuleHeader");
    header->setFixedHeight(header->sizeHint().height());

    auto layout = new QVBoxLayout(this);
    layout->setContentsMargins({});
    layout->setSpacing(0);
    layout->addWidget(header);
    layout->addLayout(m_moduleLayout, 1);
    layout->addWidget(m_buttons);
    m_buttons->setContentsMargins(24, 8, 24, 16);
    m_buttons->button(QDialogButtonBox::Apply)->setDefault(true);

    connect(m_buttons->button(QDialogButtonBox::Apply), &QPushButton::clicked, this, &ModulePage::save);
    connect(m_buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this] {
        m_module->load();
    });
    connect(m_buttons->button(QDialogButtonBox::RestoreDefaults), &QPushButton::clicked, this, [this] {
        m_userInteracted = true;
        m_module->defaults();
    });

    // Groups quick successive changes, such as dragging a slider, into one save.
    m_applyTimer.setSingleShot(true);
    m_applyTimer.setInterval(300ms);
    connect(&m_applyTimer, &QTimer::timeout, this, &ModulePage::save);
}

ModulePage::~ModulePage()
{
    close();
}

void ModulePage::open(const Module &module)
{
    close();

    m_moduleId = module.id;
    m_moduleName = module.name;
    m_informative = module.informative;
    load(module, m_skinnedEngine);
    if (m_module->inherits("KCMError")) {
        // KCMUtils has already logged why. The usual reason is that the module's QML depends
        // on some detail that our components do not reproduce.
        qWarning().noquote() << module.id << "opens without the Windows 11 look";
        if (!m_plainEngine) {
            m_plainEngine = createModuleEngine();
        }
        unload();
        load(module, m_plainEngine);
    }
    if (QQuickItem *qmlRoot = findQmlRoot()) {
        followSubpages(qmlRoot);
    }

    connect(m_module, &KCModule::needsSaveChanged, this, &ModulePage::moduleChanged);
    connect(m_module, &KCModule::representsDefaultsChanged, this, &ModulePage::updateButtons);
    connect(m_module, &KCModule::buttonsChanged, this, &ModulePage::updateButtons);
    if (m_qmlModule) {
        connect(m_qmlModule, &KQuickConfigModule::supportsInstantApplyChanged, this, &ModulePage::updateButtons);
    }
    connect(m_module, &KCModule::authActionNameChanged, this, &ModulePage::updateButtons);

    m_userInteracted = false;
    qApp->installEventFilter(this);
    QMetaObject::invokeMethod(m_module, &KCModule::load, Qt::QueuedConnection);
    updateButtons();
}

void ModulePage::load(const Module &module, const std::shared_ptr<QQmlEngine> &engine)
{
    // QtWidgets modules draw straight on their parent and install a layout on it, so
    // it has to be an empty widget that comes and goes with the module.
    m_container = new QWidget(this);
    m_moduleLayout->addWidget(m_container);
    // Never null: on failure the loader returns a module that shows the error.
    m_module = KCModuleLoader::loadModule(module.metaData, m_container, {}, engine);
    if (m_module->widget() != m_container && !m_container->layout()) {
        auto layout = new QVBoxLayout(m_container);
        layout->setContentsMargins({});
        layout->addWidget(m_module->widget());
    }
    if (!m_module->inherits("KCModuleQml")) {
        FormCards::install(m_container);
        // Unlike the QML ones, they do not scroll on their own.
        m_scroll = new QScrollArea(this);
        m_scroll->setFrameShape(QFrame::NoFrame);
        m_scroll->setWidgetResizable(true);
        m_scroll->setWidget(m_container);
        m_moduleLayout->addWidget(m_scroll);
    }
    m_container->show();
    m_qmlModule = nullptr;
    if (QQuickItem *qmlRoot = findQmlRoot()) {
        m_qmlModule = qobject_cast<KQuickConfigModule *>(qmlContext(qmlRoot)->contextProperty(QStringLiteral("kcm")).value<QObject *>());
    }
}

void ModulePage::unload()
{
    delete m_module;
    m_module = nullptr;
    delete m_container;
    m_container = nullptr;
    delete m_scroll;
    m_scroll = nullptr;
    m_qmlModule = nullptr;
}

void ModulePage::close()
{
    qApp->removeEventFilter(this);
    m_applyTimer.stop();
    m_moduleId.clear();
    if (m_module) {
        m_module->disconnect(this);
        unload();
    }
}

QString ModulePage::moduleId() const
{
    return m_moduleId;
}

bool ModulePage::confirmLeave()
{
    // Some modules report changes just for being opened; those are not the user's.
    if (!m_module || !m_module->needsSave() || !m_userInteracted) {
        return true;
    }
    if (supportsInstantApply()) {
        save();
        return true;
    }

    const auto answer = QMessageBox::question(this,
                                              i18nc("@title:window", "Unsaved changes"),
                                              i18nc("@info", "The settings in “%1” have changed. Do you want to apply them?", m_moduleName),
                                              QMessageBox::Apply | QMessageBox::Discard | QMessageBox::Cancel,
                                              QMessageBox::Apply);
    if (answer == QMessageBox::Apply) {
        save();
    }
    return answer != QMessageBox::Cancel;
}

bool ModulePage::eventFilter(QObject *watched, QEvent *event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::KeyPress:
    case QEvent::Wheel:
    case QEvent::TouchBegin:
    case QEvent::TabletPress: {
        const auto widget = qobject_cast<QWidget *>(watched);
        if (widget && m_container && (widget == m_container || m_container->isAncestorOf(widget))) {
            m_userInteracted = true;
            qApp->removeEventFilter(this);
        }
        break;
    }
    default:
        break;
    }
    return QWidget::eventFilter(watched, event);
}

/** Root of the QML that KCMUtils wraps modules in. There is no API to reach it. */
QQuickItem *ModulePage::findQmlRoot() const
{
    // QtWidgets modules may also have some QML inside.
    if (!m_module->inherits("KCModuleQml")) {
        return nullptr;
    }
    const auto view = m_container->findChild<QQuickWidget *>();
    return view ? view->rootObject() : nullptr;
}

void ModulePage::followSubpages(QQuickItem *qmlRoot)
{
    const QVariant stack = qmlRoot->property("pageStack");
    if (!stack.value<QObject *>()) {
        return;
    }
    QQmlComponent component(qmlEngine(qmlRoot), "org.plasmacenter.ui", "ModuleNavigation");
    m_navigation = component.createWithInitialProperties({{QStringLiteral("stack"), stack}});
    if (!m_navigation) {
        qWarning() << component.errorString();
        return;
    }
    m_navigation->setParent(qmlRoot);
    connect(m_navigation, SIGNAL(subpagesChanged()), this, SLOT(reportSubpages()));
    reportSubpages();
}

void ModulePage::reportSubpages()
{
    Q_EMIT subpagesChanged(m_navigation->property("subpages").toStringList());
}

void ModulePage::openSubpage(int depth)
{
    if (m_navigation) {
        QMetaObject::invokeMethod(m_navigation, "openSubpage", depth);
    }
}

/**
 * Asks the QML module itself, because the KCModule that wraps it does not forward
 * supportsInstantApply() and always reports true (seen in KCMUtils 6.33). When in
 * doubt the answer is no, and the user gets an Apply button.
 *
 * Modules that need authorization would ask for the password on every change.
 */
bool ModulePage::supportsInstantApply() const
{
    return m_qmlModule && m_qmlModule->supportsInstantApply() && !m_qmlModule->needsAuthorization() && !m_module->needsAuthorization()
        && (m_module->buttons() & KCModule::Apply);
}

void ModulePage::moduleChanged()
{
    // Merely opening a page must never write to the user's configuration, and some
    // modules mark themselves as changed while loading.
    if (m_module->needsSave() && m_userInteracted && supportsInstantApply()) {
        m_applyTimer.start();
    }
    updateButtons();
}

void ModulePage::save()
{
    m_applyTimer.stop();
    m_module->save();
}

void ModulePage::updateButtons()
{
    // Those of the Info Center have the default buttons, but they do nothing.
    const auto buttons = m_informative ? KCModule::NoAdditionalButton : m_module->buttons();
    const bool canApply = buttons & KCModule::Apply;
    const bool pending = m_module->needsSave();
    // With instant apply there is nothing to confirm, except for changes that were
    // already there when the module was opened: those are never saved on their own.
    const bool manual = canApply && (!supportsInstantApply() || (pending && !m_applyTimer.isActive()));

    QPushButton *apply = m_buttons->button(QDialogButtonBox::Apply);
    QPushButton *reset = m_buttons->button(QDialogButtonBox::Reset);
    QPushButton *defaults = m_buttons->button(QDialogButtonBox::RestoreDefaults);

    apply->setVisible(manual);
    apply->setEnabled(pending);
    reset->setVisible(manual);
    reset->setEnabled(pending);
    defaults->setVisible(buttons & KCModule::Default);
    defaults->setEnabled(!m_module->representsDefaults());
    m_buttons->setVisible(manual || (buttons & KCModule::Default));
}
