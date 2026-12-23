#pragma once

#include <QObject>

class QFormLayout;
class QWidget;

/**
 * Turns the forms of a QtWidgets module into cards, with the title on the left and the
 * control on the right, like FormLayout.qml does in the QML ones.
 */
class FormCards : public QObject
{
    Q_OBJECT
public:
    /** Also takes care of the forms that the module adds later. */
    static void install(QWidget *module);
    /** For the modules that others open in a dialog, such as the settings of an effect. */
    static void installOnDialogs();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    explicit FormCards(QFormLayout *form);

    static void apply(QWidget *module);

    void arrange();
    void paint(QWidget *widget) const;

    QFormLayout *const m_form;
};
