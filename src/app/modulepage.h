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
class QVBoxLayout;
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

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QQuickItem *findQmlRoot() const;
    void hideModuleTitle(QQuickItem *qmlRoot);
    bool supportsInstantApply() const;
    void moduleChanged();
    void save();
    void updateButtons();

    std::shared_ptr<QQmlEngine> m_moduleEngine;
    QVBoxLayout *m_moduleLayout;
    QDialogButtonBox *m_buttons;
    QTimer m_applyTimer;

    QWidget *m_container = nullptr; ///< Parent of everything m_module draws
    KCModule *m_module = nullptr;
    QPointer<KQuickConfigModule> m_qmlModule; ///< What m_module wraps, if it is a QML module
    QString m_moduleId;
    QString m_moduleName;
    bool m_widgetBased = false;
    bool m_userInteracted = false;
};
