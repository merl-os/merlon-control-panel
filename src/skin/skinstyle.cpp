#include "skinstyle.h"

#include <QAbstractItemView>
#include <QApplication>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QTabBar>
#include <QTextEdit>

#include <cmath>

namespace
{
constexpr qreal s_controlRadius = 4;
constexpr qreal s_cardRadius = 4;
constexpr int s_switchWidth = 40;
constexpr int s_switchHeight = 20;
constexpr int s_switchSpacing = 10;

bool isSwitch(const QWidget *widget)
{
    return widget && widget->property(SkinStyle::s_switchProperty).toBool();
}

QColor withAlpha(QColor color, qreal alpha)
{
    color.setAlphaF(float(alpha));
    return color;
}

bool isDark(const QPalette &palette)
{
    return palette.color(QPalette::Window).lightness() < 128;
}

QColor ink(const QPalette &palette)
{
    return palette.color(QPalette::WindowText);
}

QColor accent(const QStyleOption *option)
{
    return option->state & QStyle::State_Enabled ? option->palette.color(QPalette::Active, QPalette::Highlight) : withAlpha(ink(option->palette), 0.3);
}

/** Restores the painter, so that no early return can forget to. */
class PainterScope
{
public:
    explicit PainterScope(QPainter *painter)
        : m_painter(painter)
    {
        m_painter->save();
        m_painter->setRenderHint(QPainter::Antialiasing);
    }
    ~PainterScope()
    {
        m_painter->restore();
    }
    Q_DISABLE_COPY_MOVE(PainterScope)

private:
    QPainter *const m_painter;
};

/** Translucent over whatever is behind, which may be the page or a card. */
QColor controlFill(const QStyleOption *option)
{
    const bool enabled = option->state & QStyle::State_Enabled;
    const bool pressed = enabled && (option->state & QStyle::State_Sunken);
    const bool hovered = enabled && (option->state & QStyle::State_MouseOver);
    if (isDark(option->palette)) {
        return withAlpha(Qt::white, !enabled ? 0.04 : pressed ? 0.035 : hovered ? 0.1 : 0.065);
    }
    return withAlpha(Qt::white, !enabled ? 0.3 : pressed ? 0.35 : hovered ? 0.5 : 0.75);
}

void drawFrame(QPainter *painter, const QRectF &rect, qreal radius, const QColor &fill, const QColor &border)
{
    painter->setBrush(fill);
    painter->setPen(border.alpha() ? QPen(border, 1) : QPen(Qt::NoPen));
    painter->drawRoundedRect(rect.adjusted(0.5, 0.5, -0.5, -0.5), radius, radius);
}

/** The button that does what the page is for, such as "Apply". */
bool isPrimary(const QStyleOption *option)
{
    const auto button = qstyleoption_cast<const QStyleOptionButton *>(option);
    return button && (button->features & QStyleOptionButton::DefaultButton) && !(button->features & QStyleOptionButton::Flat)
        && (option->state & QStyle::State_Enabled);
}

/** Background of buttons and combo boxes. */
void drawButton(const QStyleOption *option, QPainter *painter)
{
    if (isPrimary(option)) {
        const PainterScope scope(painter);
        const qreal strength = option->state & QStyle::State_Sunken ? 0.8 : option->state & QStyle::State_MouseOver ? 0.9 : 1;
        drawFrame(painter,
                  QRectF(option->rect).adjusted(1, 1, -1, -1),
                  s_controlRadius,
                  withAlpha(accent(option), strength),
                  withAlpha(ink(option->palette), 0.09));
        return;
    }
    const PainterScope scope(painter);
    const QRectF rect = QRectF(option->rect).adjusted(1, 1, -1, -1);
    const bool focused = (option->state & QStyle::State_HasFocus) && (option->state & QStyle::State_KeyboardFocusChange);
    drawFrame(painter, rect, s_controlRadius, controlFill(option), focused ? accent(option) : withAlpha(ink(option->palette), 0.09));
    if (!focused && !isDark(option->palette)) {
        // The faint shadow under the controls of the light theme.
        painter->setPen(QPen(withAlpha(Qt::black, 0.16), 1));
        painter->drawLine(QPointF(rect.left() + s_controlRadius, rect.bottom() - 0.5), QPointF(rect.right() - s_controlRadius, rect.bottom() - 0.5));
    }
}

/** Background of anything one can type in: the bottom edge stands out and marks the focus. */
void drawField(const QStyleOption *option, QPainter *painter)
{
    const PainterScope scope(painter);
    const QRectF rect = QRectF(option->rect).adjusted(1, 1, -1, -1);
    const bool enabled = option->state & QStyle::State_Enabled;
    const bool focused = enabled && (option->state & QStyle::State_HasFocus);
    QColor fill = controlFill(option);
    if (focused) {
        fill = isDark(option->palette) ? withAlpha(Qt::black, 0.3) : QColor(Qt::white);
    }
    drawFrame(painter, rect, s_controlRadius, fill, withAlpha(ink(option->palette), 0.09));
    if (enabled) {
        const qreal thickness = focused ? 2 : 1;
        QPainterPath outline;
        outline.addRoundedRect(rect, s_controlRadius, s_controlRadius);
        painter->setClipPath(outline, Qt::IntersectClip);
        painter->fillRect(QRectF(rect.left(), rect.bottom() - thickness, rect.width(), thickness),
                          focused ? accent(option) : withAlpha(ink(option->palette), 0.45));
    }
}

void drawChevron(const QStyleOption *option, QPainter *painter, const QRectF &rect, bool up, bool enabled)
{
    const PainterScope scope(painter);
    const QPointF center = rect.center();
    const qreal size = 3.5;
    const qreal direction = up ? -1 : 1;
    painter->setPen(QPen(withAlpha(ink(option->palette), enabled ? 0.75 : 0.3), 1.2, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    painter->drawPolyline(
        QPolygonF{center + QPointF(-size, -size / 2 * direction), center + QPointF(0, size / 2 * direction), center + QPointF(size, -size / 2 * direction)});
}

QRectF centeredSquare(const QRect &rect, qreal size)
{
    const qreal side = std::min<qreal>({size, qreal(rect.width()), qreal(rect.height())});
    QRectF square(0, 0, side, side);
    square.moveCenter(QRectF(rect).center());
    return square;
}

QColor emptyIndicatorBorder(const QStyleOption *option)
{
    return withAlpha(ink(option->palette), option->state & QStyle::State_Enabled ? 0.55 : 0.25);
}

QColor hoverFill(const QStyleOption *option)
{
    const bool hovered = (option->state & QStyle::State_Enabled) && (option->state & QStyle::State_MouseOver);
    return withAlpha(ink(option->palette), hovered ? 0.08 : 0.03);
}

QColor onAccent(const QStyleOption *option)
{
    return option->palette.color(QPalette::Active, QPalette::HighlightedText);
}

void drawCheckBox(const QStyleOption *option, QPainter *painter)
{
    const PainterScope scope(painter);
    const QRectF box = centeredSquare(option->rect, 18);
    const bool partial = option->state & QStyle::State_NoChange;
    if (!partial && !(option->state & QStyle::State_On)) {
        drawFrame(painter, box, 3, hoverFill(option), emptyIndicatorBorder(option));
        return;
    }
    drawFrame(painter, box, 3, accent(option), Qt::transparent);
    painter->setPen(QPen(onAccent(option), 1.5, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    painter->setBrush(Qt::NoBrush);
    const auto at = [&box](qreal x, qreal y) {
        return QPointF(box.left() + box.width() * x, box.top() + box.height() * y);
    };
    if (partial) {
        painter->drawLine(at(0.3, 0.5), at(0.7, 0.5));
    } else {
        painter->drawPolyline(QPolygonF{at(0.27, 0.52), at(0.43, 0.68), at(0.74, 0.34)});
    }
}

void drawSwitch(const QStyleOption *option, QPainter *painter)
{
    const PainterScope scope(painter);
    QRectF track(0, 0, s_switchWidth, s_switchHeight);
    track.moveCenter(QRectF(option->rect).center());
    const bool on = option->state & QStyle::State_On;
    const bool hovered = (option->state & QStyle::State_Enabled) && (option->state & QStyle::State_MouseOver);
    drawFrame(painter, track, s_switchHeight / 2, on ? accent(option) : hoverFill(option), on ? QColor(Qt::transparent) : emptyIndicatorBorder(option));
    const qreal radius = hovered ? 7 : 6;
    painter->setPen(Qt::NoPen);
    painter->setBrush(on ? onAccent(option) : withAlpha(ink(option->palette), option->state & QStyle::State_Enabled ? 0.75 : 0.3));
    painter->drawEllipse(QPointF(on ? track.right() - s_switchHeight / 2 : track.left() + s_switchHeight / 2, track.center().y()), radius, radius);
}

void drawRadioButton(const QStyleOption *option, QPainter *painter)
{
    const PainterScope scope(painter);
    const QRectF circle = centeredSquare(option->rect, 18);
    if (!(option->state & QStyle::State_On)) {
        drawFrame(painter, circle, circle.width() / 2, hoverFill(option), emptyIndicatorBorder(option));
        return;
    }
    drawFrame(painter, circle, circle.width() / 2, accent(option), Qt::transparent);
    const bool hovered = (option->state & QStyle::State_Enabled) && (option->state & QStyle::State_MouseOver);
    painter->setPen(Qt::NoPen);
    painter->setBrush(onAccent(option));
    painter->drawEllipse(circle.center(), hovered ? 5 : 4, hovered ? 5 : 4);
}

void drawTab(const QStyleOptionTab *tab, QPainter *painter)
{
    const PainterScope scope(painter);
    const QRectF rect = QRectF(tab->rect).adjusted(2, 2, -2, -4);
    const bool selected = tab->state & QStyle::State_Selected;
    if ((tab->state & QStyle::State_MouseOver) && (tab->state & QStyle::State_Enabled) && !selected) {
        drawFrame(painter, rect, s_controlRadius, withAlpha(ink(tab->palette), 0.06), Qt::transparent);
    }
    if (!selected) {
        return;
    }
    const bool vertical = tab->shape == QTabBar::RoundedWest || tab->shape == QTabBar::RoundedEast || tab->shape == QTabBar::TriangularWest
        || tab->shape == QTabBar::TriangularEast;
    painter->setPen(Qt::NoPen);
    painter->setBrush(accent(tab));
    if (vertical) {
        painter->drawRoundedRect(QRectF(tab->rect.left() + 1, rect.center().y() - 8, 3, 16), 1.5, 1.5);
    } else {
        painter->drawRoundedRect(QRectF(rect.center().x() - 12, tab->rect.bottom() - 3, 24, 3), 1.5, 1.5);
    }
}
}

void SkinStyle::install()
{
    if (qEnvironmentVariableIsSet("PLASMACENTER_NO_SKIN") || qobject_cast<SkinStyle *>(QApplication::style())) {
        return;
    }
    // By name: the current one is deleted when it is replaced.
    QApplication::setStyle(new SkinStyle(QApplication::style()->name()));
}

void SkinStyle::polish(QWidget *widget)
{
    QProxyStyle::polish(widget);
    // Lists and texts are cards, drawn by their frame.
    if (qobject_cast<QAbstractItemView *>(widget) || qobject_cast<QTextEdit *>(widget)) {
        const auto view = static_cast<QAbstractScrollArea *>(widget);
        if (view->frameShape() == QFrame::StyledPanel && view->viewport()) {
            view->viewport()->setAutoFillBackground(false);
        }
    }
    if (const auto tabs = qobject_cast<QTabBar *>(widget)) {
        tabs->setExpanding(false);
    }
}

int SkinStyle::pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const
{
    if (isSwitch(widget)) {
        if (metric == PM_IndicatorWidth) {
            return s_switchWidth;
        }
        if (metric == PM_IndicatorHeight) {
            return s_switchHeight;
        }
    }
    return QProxyStyle::pixelMetric(metric, option, widget);
}

void SkinStyle::drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    switch (element) {
    case PE_IndicatorCheckBox:
        if (isSwitch(widget)) {
            drawSwitch(option, painter);
        } else {
            drawCheckBox(option, painter);
        }
        return;
    case PE_IndicatorItemViewItemCheck:
        drawCheckBox(option, painter);
        return;
    case PE_IndicatorRadioButton:
        drawRadioButton(option, painter);
        return;
    case PE_PanelLineEdit:
    case PE_FrameLineEdit: {
        const auto frame = qstyleoption_cast<const QStyleOptionFrame *>(option);
        // Those inside a combo box or a spin box have no frame of their own.
        if (frame && frame->lineWidth > 0) {
            drawField(option, painter);
        }
        return;
    }
    case PE_FrameGroupBox: {
        const PainterScope scope(painter);
        drawFrame(painter,
                  option->rect,
                  s_cardRadius,
                  withAlpha(ink(option->palette), isDark(option->palette) ? 0.045 : 0.02),
                  withAlpha(ink(option->palette), 0.08));
        return;
    }
    case PE_FrameTabWidget:
    case PE_FrameTabBarBase:
        return;
    default:
        QProxyStyle::drawPrimitive(element, option, painter, widget);
    }
}

void SkinStyle::drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const
{
    switch (element) {
    case CE_PushButtonBevel:
        if (const auto button = qstyleoption_cast<const QStyleOptionButton *>(option)) {
            const bool active = option->state & (State_MouseOver | State_Sunken | State_On);
            if (!(button->features & QStyleOptionButton::Flat) || active) {
                drawButton(option, painter);
            }
            if (option->state & State_On) {
                const PainterScope scope(painter);
                drawFrame(painter, QRectF(option->rect).adjusted(1, 1, -1, -1), s_controlRadius, withAlpha(accent(option), 0.25), accent(option));
            }
            return;
        }
        break;
    case CE_PushButtonLabel:
        if (isPrimary(option)) {
            QStyleOptionButton label(*qstyleoption_cast<const QStyleOptionButton *>(option));
            // Breeze would choose the colour of the text by the state, for its own background.
            label.state &= ~(State_HasFocus | State_Sunken | State_MouseOver);
            label.palette.setColor(QPalette::ButtonText, option->palette.color(QPalette::Active, QPalette::HighlightedText));
            QProxyStyle::drawControl(element, &label, painter, widget);
            return;
        }
        break;
    case CE_CheckBox:
        if (const auto button = qstyleoption_cast<const QStyleOptionButton *>(option); button && isSwitch(widget)) {
            QStyleOptionButton part(*button);
            part.rect = proxy()->subElementRect(SE_CheckBoxIndicator, option, widget);
            drawSwitch(&part, painter);
            part.rect = proxy()->subElementRect(SE_CheckBoxContents, option, widget);
            proxy()->drawControl(CE_CheckBoxLabel, &part, painter, widget);
            return;
        }
        break;
    case CE_TabBarTabShape:
        if (const auto tab = qstyleoption_cast<const QStyleOptionTab *>(option)) {
            drawTab(tab, painter);
            return;
        }
        break;
    case CE_ShapedFrame:
        if (const auto view = qobject_cast<const QAbstractScrollArea *>(widget); view && view->frameShape() == QFrame::StyledPanel) {
            const PainterScope scope(painter);
            const bool dark = isDark(option->palette);
            drawFrame(painter,
                      option->rect,
                      s_cardRadius,
                      dark ? withAlpha(Qt::white, 0.045) : withAlpha(Qt::white, 0.7),
                      withAlpha(ink(option->palette), 0.08));
            return;
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawControl(element, option, painter, widget);
}

void SkinStyle::drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const
{
    switch (control) {
    case CC_ComboBox:
        if (const auto combo = qstyleoption_cast<const QStyleOptionComboBox *>(option)) {
            if (combo->frame && (combo->subControls & SC_ComboBoxFrame)) {
                if (combo->editable) {
                    drawField(option, painter);
                } else {
                    drawButton(option, painter);
                }
            }
            if (combo->subControls & SC_ComboBoxArrow) {
                const QRect arrow = proxy()->subControlRect(control, option, SC_ComboBoxArrow, widget);
                drawChevron(option, painter, arrow, false, option->state & State_Enabled);
            }
            return;
        }
        break;
    case CC_SpinBox:
        if (const auto spin = qstyleoption_cast<const QStyleOptionSpinBox *>(option)) {
            if (spin->frame && (spin->subControls & SC_SpinBoxFrame)) {
                drawField(option, painter);
            }
            for (const auto &[part, step] :
                 {std::pair(SC_SpinBoxUp, QAbstractSpinBox::StepUpEnabled), std::pair(SC_SpinBoxDown, QAbstractSpinBox::StepDownEnabled)}) {
                if (!(spin->subControls & part)) {
                    continue;
                }
                const QRect rect = proxy()->subControlRect(control, option, part, widget);
                const bool enabled = (option->state & State_Enabled) && (spin->stepEnabled & step);
                if (enabled && (spin->activeSubControls & part)) {
                    const PainterScope scope(painter);
                    drawFrame(painter, QRectF(rect).adjusted(1, 1, -1, -1), 3, withAlpha(ink(option->palette), 0.1), Qt::transparent);
                }
                drawChevron(option, painter, rect, part == SC_SpinBoxUp, enabled);
            }
            return;
        }
        break;
    case CC_ScrollBar:
        if (const auto bar = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            if (bar->minimum == bar->maximum) {
                return;
            }
            const PainterScope scope(painter);
            QRectF handle = proxy()->subControlRect(control, option, SC_ScrollBarSlider, widget);
            const qreal thickness = option->state & State_MouseOver ? 6 : 3;
            const QPointF center = handle.center();
            bar->orientation == Qt::Vertical ? handle.setWidth(thickness) : handle.setHeight(thickness);
            handle.moveCenter(center);
            painter->setPen(Qt::NoPen);
            painter->setBrush(withAlpha(ink(option->palette), bar->activeSubControls & SC_ScrollBarSlider ? 0.6 : 0.4));
            painter->drawRoundedRect(handle, thickness / 2, thickness / 2);
            return;
        }
        break;
    case CC_GroupBox:
        if (const auto box = qstyleoption_cast<const QStyleOptionGroupBox *>(option); box && (box->subControls & SC_GroupBoxLabel)) {
            // The rest as usual, and the title apart: Breeze centers it.
            QStyleOptionGroupBox rest(*box);
            rest.subControls &= ~SC_GroupBoxLabel;
            QProxyStyle::drawComplexControl(control, &rest, painter, widget);
            const PainterScope scope(painter);
            QFont font = painter->font();
            font.setWeight(QFont::DemiBold);
            painter->setFont(font);
            drawItemText(painter,
                         proxy()->subControlRect(control, option, SC_GroupBoxLabel, widget),
                         int(Qt::AlignVCenter | Qt::TextShowMnemonic) | int(visualAlignment(option->direction, Qt::AlignLeft)),
                         option->palette,
                         option->state & State_Enabled,
                         box->text,
                         QPalette::WindowText);
            return;
        }
        break;
    case CC_Slider:
        if (const auto slider = qstyleoption_cast<const QStyleOptionSlider *>(option)) {
            const PainterScope scope(painter);
            const QRectF groove = proxy()->subControlRect(control, option, SC_SliderGroove, widget);
            const QPointF handle = QRectF(proxy()->subControlRect(control, option, SC_SliderHandle, widget)).center();
            const bool horizontal = slider->orientation == Qt::Horizontal;
            QRectF track = groove;
            if (horizontal) {
                track.setHeight(4);
                track.moveCenter(QPointF(groove.center().x(), handle.y()));
            } else {
                track.setWidth(4);
                track.moveCenter(QPointF(handle.x(), groove.center().y()));
            }
            if (slider->tickPosition != QSlider::NoTicks) {
                QStyleOptionSlider ticks(*slider);
                ticks.subControls = SC_SliderTickmarks;
                QProxyStyle::drawComplexControl(control, &ticks, painter, widget);
            }
            painter->setPen(Qt::NoPen);
            painter->setBrush(withAlpha(ink(option->palette), 0.35));
            painter->drawRoundedRect(track, 2, 2);
            QRectF filled = track;
            // "Upside down" says at which end the minimum is.
            if (horizontal) {
                slider->upsideDown ? filled.setLeft(handle.x()) : filled.setRight(handle.x());
            } else {
                slider->upsideDown ? filled.setTop(handle.y()) : filled.setBottom(handle.y());
            }
            painter->setBrush(accent(option));
            painter->drawRoundedRect(filled, 2, 2);

            const bool pressed = (option->state & State_Sunken) && (slider->activeSubControls & SC_SliderHandle);
            const bool hovered = slider->activeSubControls & SC_SliderHandle;
            painter->setBrush(option->palette.color(QPalette::Window).lighter(isDark(option->palette) ? 160 : 100));
            painter->setPen(QPen(withAlpha(ink(option->palette), 0.15), 1));
            painter->drawEllipse(handle, 9.5, 9.5);
            const qreal dot = pressed ? 4 : hovered ? 7 : 5.5;
            painter->setPen(Qt::NoPen);
            painter->setBrush(accent(option));
            painter->drawEllipse(handle, dot, dot);
            return;
        }
        break;
    default:
        break;
    }
    QProxyStyle::drawComplexControl(control, option, painter, widget);
}

QRect SkinStyle::subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const
{
    const QRect rect = QProxyStyle::subControlRect(control, option, subControl, widget);
    if (control != CC_GroupBox || (subControl != SC_GroupBoxLabel && subControl != SC_GroupBoxCheckBox)) {
        return rect;
    }
    // Titles start on the left, after the check box if there is one.
    const auto box = qstyleoption_cast<const QStyleOptionGroupBox *>(option);
    const int checkBox = box && (box->subControls & SC_GroupBoxCheckBox) ? proxy()->pixelMetric(PM_IndicatorWidth, option, widget) + 8 : 0;
    QRect result(option->rect.left() + 2, rect.top(), rect.width(), rect.height());
    if (subControl == SC_GroupBoxLabel) {
        result.setLeft(result.left() + checkBox);
        result.setRight(option->rect.right());
    }
    return visualRect(option->direction, option->rect, result);
}

QRect SkinStyle::subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const
{
    if (isSwitch(widget)) {
        const QRect &rect = option->rect;
        switch (element) {
        case SE_CheckBoxIndicator:
            return visualRect(option->direction, rect, QRect(rect.left(), rect.center().y() - s_switchHeight / 2 + 1, s_switchWidth, s_switchHeight));
        case SE_CheckBoxContents:
            return visualRect(option->direction, rect, rect.adjusted(s_switchWidth + s_switchSpacing, 0, 0, 0));
        case SE_CheckBoxFocusRect:
        case SE_CheckBoxClickRect:
            return rect;
        default:
            break;
        }
    }
    return QProxyStyle::subElementRect(element, option, widget);
}

QSize SkinStyle::sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &contents, const QWidget *widget) const
{
    if (type == CT_CheckBox && isSwitch(widget)) {
        const int text = contents.width() > 0 ? contents.width() + s_switchSpacing : 0;
        return QSize(text + s_switchWidth, std::max(contents.height(), s_switchHeight + 2));
    }
    return QProxyStyle::sizeFromContents(type, option, contents, widget);
}

int SkinStyle::styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *result) const
{
    if (hint == SH_TabBar_Alignment) {
        return Qt::AlignLeft;
    }
    return QProxyStyle::styleHint(hint, option, widget, result);
}
