#include "button.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/Decoration>
#include <KDecoration3/ScaleHelpers>

#include <QIcon>
#include <QPainter>
#include <QPainterPath>
#include <QVariant>

using namespace KDecoration3;

namespace
{
constexpr qreal s_glyphSize = 10;
constexpr qreal s_iconSize = 16;
constexpr QColor s_closeHovered(0xC4, 0x2B, 0x1C);
constexpr QColor s_closePressed(0xB4, 0x27, 0x1A);
}

Button::Button(DecorationButtonType type, Decoration *decoration, QObject *parent)
    : DecorationButton(type, decoration, parent)
{
    const auto refresh = [this] {
        update();
    };
    connect(decoration->window(), &DecoratedWindow::activeChanged, this, refresh);
    connect(decoration->window(), &DecoratedWindow::paletteChanged, this, refresh);
    connect(decoration->window(), &DecoratedWindow::iconChanged, this, [this, refresh] {
        if (this->type() == DecorationButtonType::Menu) {
            refresh();
        }
    });
}

Button::Button(QObject *parent, const QVariantList &args)
    : Button(args.at(0).value<DecorationButtonType>(), args.at(1).value<Decoration *>(), parent)
{
}

DecorationButton *Button::create(DecorationButtonType type, Decoration *decoration, QObject *parent)
{
    const auto button = new Button(type, decoration, parent);
    const DecoratedWindow *window = decoration->window();
    // Those that the window does not allow are not shown.
    switch (type) {
    case DecorationButtonType::Close:
        button->setVisible(window->isCloseable());
        connect(window, &DecoratedWindow::closeableChanged, button, &DecorationButton::setVisible);
        break;
    case DecorationButtonType::Maximize:
        button->setVisible(window->isMaximizeable());
        connect(window, &DecoratedWindow::maximizeableChanged, button, &DecorationButton::setVisible);
        break;
    case DecorationButtonType::Minimize:
        button->setVisible(window->isMinimizeable());
        connect(window, &DecoratedWindow::minimizeableChanged, button, &DecorationButton::setVisible);
        break;
    case DecorationButtonType::ContextHelp:
        button->setVisible(window->providesContextHelp());
        connect(window, &DecoratedWindow::providesContextHelpChanged, button, &DecorationButton::setVisible);
        break;
    case DecorationButtonType::Shade:
        button->setVisible(window->isShadeable());
        connect(window, &DecoratedWindow::shadeableChanged, button, &DecorationButton::setVisible);
        break;
    case DecorationButtonType::ApplicationMenu:
        button->setVisible(window->hasApplicationMenu());
        connect(window, &DecoratedWindow::hasApplicationMenuChanged, button, &DecorationButton::setVisible);
        break;
    default:
        break;
    }
    return button;
}

QSizeF Button::preferredSize(qreal barHeight) const
{
    switch (type()) {
    case DecorationButtonType::Menu:
        return {36, barHeight};
    case DecorationButtonType::Spacer:
        return {12, barHeight};
    default:
        return {46, barHeight};
    }
}

void Button::paint(QPainter *painter, const QRectF &repaintArea)
{
    Q_UNUSED(repaintArea)
    if (!isVisible() || type() == DecorationButtonType::Spacer) {
        return;
    }
    const DecoratedWindow *window = decoration()->window();
    const qreal scale = window->scale();
    const QRectF area = snapToPixelGrid(geometry(), scale);
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);

    if (type() == DecorationButtonType::Menu) {
        const QPointF corner = snapToPixelGrid(area.center() - QPointF(s_iconSize, s_iconSize) / 2, scale);
        window->icon().paint(painter, QRectF(corner, QSizeF(s_iconSize, s_iconSize)).toAlignedRect());
        painter->restore();
        return;
    }

    const auto group = window->isActive() ? ColorGroup::Active : ColorGroup::Inactive;
    QColor foreground = window->color(group, ColorRole::Foreground);
    if (type() == DecorationButtonType::Close && (isPressed() || isHovered())) {
        painter->fillRect(area, isPressed() ? s_closePressed : s_closeHovered);
        foreground = Qt::white;
    } else if (isPressed() || isHovered() || isChecked()) {
        QColor background = window->color(ColorGroup::Active, ColorRole::Foreground);
        background.setAlphaF(isPressed() ? 0.04 : isHovered() ? 0.08 : 0.05);
        // The maximize button is always "checked" in a maximized window.
        if (type() != DecorationButtonType::Maximize || isPressed() || isHovered()) {
            painter->fillRect(area, background);
        }
        if (isHovered()) {
            foreground = window->color(ColorGroup::Active, ColorRole::Foreground);
        }
    }
    if (!isEnabled()) {
        foreground.setAlphaF(0.36);
    }

    const qreal pixel = std::max(1.0, std::round(scale)) / scale;
    painter->setPen(QPen(foreground, pixel, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
    painter->setBrush(Qt::NoBrush);
    const QPointF corner = snapToPixelGrid(area.center() - QPointF(s_glyphSize, s_glyphSize) / 2, scale);
    // The lines go through the middle of the pixels.
    const QSizeF size = snapToPixelGrid(QSizeF(s_glyphSize, s_glyphSize), scale);
    paintGlyph(painter, QRectF(corner, size).adjusted(pixel / 2, pixel / 2, -pixel / 2, -pixel / 2), pixel);
    painter->restore();
}

void Button::paintGlyph(QPainter *painter, const QRectF &box, qreal pixel) const
{
    const QPointF center = box.center();
    switch (type()) {
    case DecorationButtonType::Close:
        painter->setPen(QPen(painter->pen().color(), pixel * 1.1, Qt::SolidLine, Qt::SquareCap));
        painter->drawLine(box.topLeft(), box.bottomRight());
        painter->drawLine(box.topRight(), box.bottomLeft());
        break;
    case DecorationButtonType::Maximize:
        if (isChecked()) {
            // Two sheets: the one behind only shows its top right corner.
            const qreal gap = 2 * pixel;
            painter->drawRoundedRect(box.adjusted(0, gap, -gap, 0), 1.2, 1.2);
            QPainterPath behind;
            behind.moveTo(box.left() + gap, box.top());
            behind.lineTo(box.right() - 2, box.top());
            behind.arcTo(QRectF(box.right() - 4, box.top(), 4, 4), 90, -90);
            behind.lineTo(box.right(), box.bottom() - gap);
            painter->drawPath(behind);
        } else {
            painter->drawRoundedRect(box, 1.2, 1.2);
        }
        break;
    case DecorationButtonType::Minimize: {
        const qreal y = std::floor(center.y() / pixel) * pixel + pixel / 2;
        painter->drawLine(QPointF(box.left() - pixel / 2, y), QPointF(box.right() + pixel / 2, y));
        break;
    }
    case DecorationButtonType::ApplicationMenu:
        for (const qreal y : {box.top() + pixel, center.y(), box.bottom() - pixel}) {
            painter->drawLine(QPointF(box.left(), y), QPointF(box.right(), y));
        }
        break;
    case DecorationButtonType::OnAllDesktops:
        painter->drawEllipse(center, 3, 3);
        if (isChecked()) {
            painter->setBrush(painter->pen().color());
            painter->drawEllipse(center, 1.5, 1.5);
        }
        break;
    case DecorationButtonType::KeepAbove:
    case DecorationButtonType::KeepBelow:
    case DecorationButtonType::Shade: {
        const bool up = type() == DecorationButtonType::KeepAbove || (type() == DecorationButtonType::Shade && !isChecked());
        const qreal tip = up ? center.y() - 2.5 : center.y() + 2.5;
        const qreal foot = up ? center.y() + 2.5 : center.y() - 2.5;
        painter->drawPolyline(QPolygonF{{box.left(), foot}, {center.x(), tip}, {box.right(), foot}});
        if (type() == DecorationButtonType::Shade) {
            painter->drawLine(QPointF(box.left(), box.top()), QPointF(box.right(), box.top()));
        }
        break;
    }
    case DecorationButtonType::ContextHelp: {
        QFont font = painter->font();
        font.setPixelSize(14);
        painter->setFont(font);
        painter->drawText(box.adjusted(-4, -4, 4, 4), Qt::AlignCenter, QStringLiteral("?"));
        break;
    }
    case DecorationButtonType::ExcludeFromCapture:
        painter->drawEllipse(center, 5, 3);
        painter->drawEllipse(center, 1.2, 1.2);
        if (isChecked()) {
            painter->drawLine(box.topLeft(), box.bottomRight());
        }
        break;
    default:
        break;
    }
}

#include "moc_button.cpp"
