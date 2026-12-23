#include "formcards.h"

#include "skinstyle.h"

#include <QAbstractSpinBox>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QEvent>
#include <QFormLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QQuickItem>
#include <QQuickWidget>
#include <QRadioButton>

namespace
{
constexpr int s_padding = 11; // around what is inside a card
constexpr int s_gap = 4; // between cards

/** Whether a row has a title of its own. Without one it belongs to the card above. */
bool hasTitle(const QLayoutItem *label)
{
    if (!label || !label->widget()) {
        return false;
    }
    const auto text = qobject_cast<QLabel *>(label->widget());
    return !text || !text->text().trimmed().isEmpty();
}

/** A text on its own across the whole form names what comes below. */
bool isHeading(const QFormLayout *form, int row)
{
    const QLayoutItem *item = form->itemAt(row, QFormLayout::SpanningRole);
    return item && qobject_cast<QLabel *>(item->widget());
}

/**
 * Some modules also have views in QML, with an engine of their own that Skin does not reach.
 * This is what SkinTools.clearBackdrops() does in the others.
 */
void clearBackdrops(QQuickItem *parent, const QColor &backdrop, int depth)
{
    const auto children = parent ? parent->childItems() : QList<QQuickItem *>();
    for (QQuickItem *child : children) {
        if (child->inherits("QQuickRectangle") && child->property("color").value<QColor>() == backdrop) {
            child->setProperty("color", QColor(Qt::transparent));
        }
        if (depth > 1) {
            clearBackdrops(child, backdrop, depth - 1);
        }
    }
}

bool isVisible(const QLayoutItem *item)
{
    return item && !item->isEmpty() && item->geometry().height() > 0;
}
}

void FormCards::install(QWidget *module)
{
    if (qEnvironmentVariableIsSet("PLASMACENTER_NO_SKIN")) {
        return;
    }
    apply(module);

    // Some modules build their interface when they load their settings, or even later.
    class Watcher : public QObject
    {
    public:
        using QObject::QObject;
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            if (event->type() == QEvent::LayoutRequest) {
                apply(static_cast<QWidget *>(watched));
            }
            return false;
        }
    };
    module->installEventFilter(new Watcher(module));
}

void FormCards::installOnDialogs()
{
    class Watcher : public QObject
    {
    public:
        using QObject::QObject;
        bool eventFilter(QObject *watched, QEvent *event) override
        {
            // Sent before the dialog works out its size.
            if (event->type() == QEvent::Polish) {
                if (const auto dialog = qobject_cast<QDialog *>(watched); dialog && holdsModule(dialog)) {
                    install(dialog);
                }
            }
            return false;
        }
        static bool holdsModule(const QDialog *dialog)
        {
            const auto children = dialog->findChildren<QObject *>();
            return std::ranges::any_of(children, [](const QObject *child) {
                return child->inherits("KCModule");
            });
        }
    };
    qApp->installEventFilter(new Watcher(qApp));
}

void FormCards::apply(QWidget *module)
{
    const auto views = module->findChildren<QQuickWidget *>();
    for (const QQuickWidget *view : views) {
        clearBackdrops(view->rootObject(), module->palette().color(QPalette::Active, QPalette::Base), 3);
    }
    const auto forms = module->findChildren<QFormLayout *>();
    for (QFormLayout *form : forms) {
        if (form->parentWidget() && !form->findChild<FormCards *>(Qt::FindDirectChildrenOnly)) {
            new FormCards(form); // owned by the form
        }
    }
}

FormCards::FormCards(QFormLayout *form)
    : QObject(form)
    , m_form(form)
{
    arrange();
    form->invalidate();
    form->parentWidget()->installEventFilter(this);
}

void FormCards::arrange()
{
    m_form->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    m_form->setFormAlignment(Qt::AlignLeft | Qt::AlignTop);
    m_form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    m_form->setVerticalSpacing(s_padding * 2 + s_gap);
    m_form->setHorizontalSpacing(16);
    const QMargins margins = m_form->contentsMargins();
    m_form->setContentsMargins(std::max(margins.left(), s_padding + 2),
                               std::max(margins.top(), s_padding),
                               std::max(margins.right(), s_padding + 2),
                               std::max(margins.bottom(), s_padding));

    for (int row = 0; row < m_form->rowCount(); ++row) {
        if (isHeading(m_form, row)) {
            static_cast<QLabel *>(m_form->itemAt(row, QFormLayout::SpanningRole)->widget())->setAlignment(Qt::AlignLeft | Qt::AlignBottom);
            continue;
        }
        const QLayoutItem *label = m_form->itemAt(row, QFormLayout::LabelRole);
        QLayoutItem *field = m_form->itemAt(row, QFormLayout::FieldRole);
        if (hasTitle(label)) {
            if (const auto title = qobject_cast<QLabel *>(label->widget())) {
                QString text = title->text().trimmed();
                if (text.endsWith(u':')) {
                    text.chop(1);
                    title->setText(text);
                }
            }
        }
        if (!field) {
            field = m_form->itemAt(row, QFormLayout::SpanningRole);
        }
        if (QSpacerItem *space = field ? field->spacerItem() : nullptr) {
            // The space between cards is already enough to tell groups apart.
            space->changeSize(0, 0, QSizePolicy::Minimum, QSizePolicy::Fixed);
        }
        QWidget *control = field ? field->widget() : nullptr;
        if (const auto check = qobject_cast<QCheckBox *>(control); check && !check->isTristate()) {
            // The text on the left and the switch at the end of the card.
            check->setProperty(SkinStyle::s_switchProperty, true);
            check->setLayoutDirection(qApp->isRightToLeft() ? Qt::LeftToRight : Qt::RightToLeft);
        } else if (qobject_cast<QComboBox *>(control) || qobject_cast<QAbstractSpinBox *>(control) || qobject_cast<QPushButton *>(control)) {
            field->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
            if (qobject_cast<QComboBox *>(control)) {
                control->setMinimumWidth(std::min(control->maximumWidth(), std::max(control->minimumWidth(), 180)));
            }
        }
    }
}

bool FormCards::eventFilter(QObject *watched, QEvent *event)
{
    if (event->type() == QEvent::Paint) {
        paint(static_cast<QWidget *>(watched));
    }
    return false;
}

void FormCards::paint(QWidget *widget) const
{
    QPainter painter(widget);
    painter.setRenderHint(QPainter::Antialiasing);
    const QColor ink = widget->palette().color(QPalette::WindowText);
    const bool dark = widget->palette().color(QPalette::Window).lightness() < 128;
    QColor fill = Qt::white;
    fill.setAlphaF(dark ? 0.055F : 0.7F);
    QColor border = ink;
    border.setAlphaF(0.08F);
    painter.setBrush(fill);
    painter.setPen(border);

    const QRect area = m_form->contentsRect().marginsAdded(QMargins(s_padding, 0, s_padding, 0));
    QRect card;
    const auto drawCard = [&] {
        if (card.isValid()) {
            painter.drawRoundedRect(QRectF(card).adjusted(0.5, 0.5, -0.5, -0.5), 6, 6);
        }
        card = {};
    };
    for (int row = 0; row < m_form->rowCount(); ++row) {
        if (isHeading(m_form, row)) {
            drawCard();
            continue;
        }
        const QLayoutItem *label = m_form->itemAt(row, QFormLayout::LabelRole);
        QRect content;
        for (const auto role : {QFormLayout::LabelRole, QFormLayout::FieldRole, QFormLayout::SpanningRole}) {
            if (const QLayoutItem *item = m_form->itemAt(row, role); isVisible(item)) {
                content |= item->geometry();
            }
        }
        if (!content.isValid()) {
            continue;
        }
        if (hasTitle(label)) {
            drawCard();
        }
        card |= QRect(area.left(), content.top() - s_padding, area.width(), content.height() + s_padding * 2);
    }
    drawCard();
}
