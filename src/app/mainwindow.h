#pragma once

#include <QWidget>

class ModuleCatalog;
class ModulePage;
class Navigator;
class QQmlEngine;
class QQuickWidget;
class QStackedWidget;

/** Sidebar on the left; on the right, either our QML pages or an open module. */
class MainWindow : public QWidget
{
    Q_OBJECT
public:
    MainWindow(const ModuleCatalog *catalog, Navigator *navigator, QQmlEngine *engine, QWidget *parent = nullptr);

protected:
    void changeEvent(QEvent *event) override;
    void showEvent(QShowEvent *event) override;
    void closeEvent(QCloseEvent *event) override;

private:
    void showLocation();

    const ModuleCatalog *const m_catalog;
    Navigator *const m_navigator;
    QStackedWidget *m_content;
    QQuickWidget *m_pages;
    ModulePage *m_modulePage;
};
