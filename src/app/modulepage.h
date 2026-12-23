#pragma once

#include <KPluginMetaData>
#include <QPointer>
#include <QTimer>
#include <QWidget>

#include <memory>

class KCModule;
class KQuickConfigModule;
class QDialogButtonBox;
class QQmlEngine;
class QQuickItem;
class QScrollArea;
class QVBoxLayout;
class Skin;
struct Module;

/** Hosts one Plasma settings module, with its header and its buttons. */
class ModulePage : public QWidget
{
    Q_OBJECT
public:
    /** @p uiEngine draws our header; modules get an engine of their own. */
    explicit ModulePage(QQmlEngine *uiEngine, QWidget *parent = nullptr);
    ~ModulePage() override;

    void open(const Module &module);
    void close();
    QString moduleId() const;

    /** Settles pending changes, asking if needed. False if the user wants to stay. */
    bool confirmLeave();

    /** See Navigator::openSubpage(). */
    void openSubpage(int depth);

Q_SIGNALS:
    void subpagesChanged(const QStringList &titles);

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private Q_SLOTS:
    void reportSubpages();

private:
    void load(const Module &module, const std::shared_ptr<QQmlEngine> &engine);
    void unload();
    QQuickItem *findQmlRoot() const;
    void followSubpages(QQuickItem *qmlRoot);
    bool supportsInstantApply() const;
    void moduleChanged();
    void save();
    void updateButtons();

    const std::unique_ptr<Skin> m_skin; ///< Must outlive the engine that uses it
    std::shared_ptr<QQmlEngine> m_skinnedEngine;
    std::shared_ptr<QQmlEngine> m_plainEngine; ///< For modules the skin does not suit
    QVBoxLayout *m_moduleLayout;
    QDialogButtonBox *m_buttons;
    QTimer m_applyTimer;

    QWidget *m_container = nullptr; ///< Parent of everything m_module draws
    QScrollArea *m_scroll = nullptr; ///< around the container of QtWidgets modules
    KCModule *m_module = nullptr;
    QPointer<KQuickConfigModule> m_qmlModule; ///< What m_module wraps, if it is a QML module
    QPointer<QObject> m_navigation; ///< ModuleNavigation.qml, in QML modules
    QString m_moduleId;
    QString m_moduleName;
    bool m_informative = false;
    bool m_userInteracted = false;
};
