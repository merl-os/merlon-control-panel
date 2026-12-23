#include "decoration.h"
#include "button.h"

#include <KDecoration3/DecoratedWindow>
#include <KDecoration3/DecorationSettings>
#include <KDecoration3/DecorationShadow>
#include <KDecoration3/ScaleHelpers>
#include <KPluginFactory>

#include <QFontMetricsF>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

using namespace KDecoration3;

K_PLUGIN_FACTORY_WITH_JSON(PlasmaCenterDecorationFactory, "decoration.json", registerPlugin<Frame>(); registerPlugin<Button>();)

namespace
{
constexpr qreal s_barHeight = 32;
constexpr qreal s_radius = 8;
/** Area outside the window from which it can be resized. */
constexpr qreal s_resizeArea = 8;

/** Soft shadow, a bit lower than the window. Those of all windows with the same state share it. */
std::shared_ptr<DecorationShadow> shadowFor(bool active)
{
    static std::weak_ptr<DecorationShadow> cache[2];
    if (auto shadow = cache[active].lock()) {
        return shadow;
    }
    const int reach = active ? 40 : 24;
    const int drop = active ? 10 : 5;
    const double strength = active ? 0.34 : 0.20;
    const int half = reach + int(s_radius) + drop;
    const int size = 2 * half + 1;
    const double inner = half - reach; // half of the side of the window that the picture stands for

    // Distance from a point to the window's outline: negative inside.
    const auto distance = [inner](double x, double y) {
        const double dx = std::abs(x) - inner + s_radius;
        const double dy = std::abs(y) - inner + s_radius;
        return std::hypot(std::max(dx, 0.0), std::max(dy, 0.0)) + std::min(std::max(dx, dy), 0.0) - s_radius;
    };
    QImage image(size, size, QImage::Format_ARGB32_Premultiplied);
    for (int y = 0; y < size; ++y) {
        const auto line = reinterpret_cast<QRgb *>(image.scanLine(y));
        for (int x = 0; x < size; ++x) {
            const double away = std::clamp(distance(x - half, y - half) / reach, 0.0, 1.0);
            line[x] = qRgba(0, 0, 0, int(255 * strength * std::pow(1 - away, 2.6)));
        }
    }
    // Nothing under the window itself, that could be translucent. It is higher than its shadow.
    QPainter painter(&image);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setCompositionMode(QPainter::CompositionMode_DestinationOut);
    painter.setBrush(Qt::black);
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(QRectF(reach, reach - drop, 2 * inner + 1, 2 * inner + 1), s_radius, s_radius);
    painter.end();

    auto shadow = std::make_shared<DecorationShadow>();
    shadow->setPadding(QMarginsF(reach, reach - drop, reach, reach + drop));
    shadow->setInnerShadowRect(QRectF(half, half - drop, 1, 1));
    shadow->setShadow(image);
    cache[active] = shadow;
    return shadow;
}
}

Frame::Frame(QObject *parent, const QVariantList &args)
    : KDecoration3::Decoration(parent, args)
{
}

bool Frame::init()
{
    m_left = std::make_unique<DecorationButtonGroup>(DecorationButtonGroup::Position::Left, this, &Button::create);
    m_right = std::make_unique<DecorationButtonGroup>(DecorationButtonGroup::Position::Right, this, &Button::create);

    const DecoratedWindow *w = window();
    const auto refresh = [this] {
        update();
    };
    connect(w, &DecoratedWindow::captionChanged, this, refresh);
    connect(w, &DecoratedWindow::paletteChanged, this, [this] {
        updateFrame();
        update();
    });
    connect(w, &DecoratedWindow::activeChanged, this, [this] {
        updateFrame();
        updateShadow();
        update();
    });
    connect(w, &DecoratedWindow::widthChanged, this, &Frame::updateButtons);
    // KWin applies the borders later. In a window that was already open nothing else would tell the
    // buttons the height of the bar, and they would stay half outside of it.
    connect(this, &Decoration::bordersChanged, this, &Frame::updateButtons);
    for (const auto signal : {&DecoratedWindow::maximizedChanged, &DecoratedWindow::shadedChanged}) {
        connect(w, signal, this, &Frame::updateFrame);
    }
    connect(w, &DecoratedWindow::adjacentScreenEdgesChanged, this, &Frame::updateFrame);
    connect(w, &DecoratedWindow::nextScaleChanged, this, &Frame::updateFrame);

    const auto s = settings();
    connect(s.get(), &DecorationSettings::fontChanged, this, refresh);
    connect(s.get(), &DecorationSettings::reconfigured, this, &Frame::updateButtons);
    // The groups make their buttons again with these signals: afterwards they need their size.
    connect(s.get(), &DecorationSettings::decorationButtonsLeftChanged, this, &Frame::updateButtons, Qt::QueuedConnection);
    connect(s.get(), &DecorationSettings::decorationButtonsRightChanged, this, &Frame::updateButtons, Qt::QueuedConnection);

    updateFrame();
    updateShadow();
    return true;
}

BorderRadius Frame::corners() const
{
    const DecoratedWindow *w = window();
    if (w->isMaximized() || !settings()->isAlphaChannelSupported()) {
        return {};
    }
    // Square where the window touches the edges of the screen.
    const Qt::Edges edges = w->adjacentScreenEdges();
    const auto radius = [edges](Qt::Edges those) {
        return edges & those ? 0 : s_radius;
    };
    return BorderRadius(radius(Qt::TopEdge | Qt::LeftEdge),
                        radius(Qt::TopEdge | Qt::RightEdge),
                        radius(Qt::BottomEdge | Qt::RightEdge),
                        radius(Qt::BottomEdge | Qt::LeftEdge));
}

void Frame::updateFrame()
{
    const DecoratedWindow *w = window();
    const qreal scale = w->nextScale();
    setBorders(QMarginsF(0, snapToPixelGrid(s_barHeight, scale), 0, 0));

    const BorderRadius radius = corners();
    setBorderRadius(radius);
    if (w->isMaximized()) {
        setResizeOnlyBorders({});
        setBorderOutline({});
    } else {
        setResizeOnlyBorders(QMarginsF(s_resizeArea, s_resizeArea, s_resizeArea, s_resizeArea));
        // Darker line around a light window, lighter around a dark one.
        const bool dark = qGray(w->color(ColorGroup::Active, ColorRole::TitleBar).rgb()) < 128;
        QColor line = dark ? Qt::white : Qt::black;
        line.setAlphaF(w->isActive() ? 0.20 : 0.13);
        setBorderOutline(BorderOutline(pixelSize(scale), line, radius));
    }
    setOpaque(w->isMaximized());
    updateButtons();
}

void Frame::updateShadow()
{
    setShadow(shadowFor(window()->isActive()));
}

void Frame::updateButtons()
{
    const qreal width = size().width();
    setTitleBar(QRectF(0, 0, width, borderTop()));
    for (DecorationButtonGroup *group : {m_left.get(), m_right.get()}) {
        for (DecorationButton *button : group->buttons()) {
            button->setGeometry(QRectF(QPointF(0, 0), static_cast<Button *>(button)->preferredSize(borderTop())));
        }
    }
    m_left->setPos(QPointF(m_left->buttons().isEmpty() ? 0 : 4, 0));
    m_right->setPos(QPointF(width - m_right->geometry().width(), 0));
    update();
}

void Frame::paint(QPainter *painter, const QRectF &repaintArea)
{
    const DecoratedWindow *w = window();
    const auto group = w->isActive() ? ColorGroup::Active : ColorGroup::Inactive;
    const QRectF bar(0, 0, size().width(), borderTop());

    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    const BorderRadius radius = borderRadius();
    const qreal left = radius.topLeft();
    const qreal right = radius.topRight();
    QPainterPath shape;
    shape.moveTo(0, bar.bottom());
    shape.lineTo(0, left);
    shape.arcTo(QRectF(0, 0, 2 * left, 2 * left), 180, -90);
    shape.lineTo(bar.right() - right, 0);
    shape.arcTo(QRectF(bar.right() - 2 * right, 0, 2 * right, 2 * right), 90, -90);
    shape.lineTo(bar.bottomRight());
    shape.closeSubpath();
    if (left > 0 || right > 0) {
        // Also the red of the close button follows the corner.
        painter->setClipPath(shape);
    }
    painter->fillPath(shape, w->color(group, ColorRole::TitleBar));

    const qreal start = m_left->buttons().isEmpty() ? 12 : m_left->geometry().right() + 2;
    const QRectF room(start, 0, m_right->geometry().left() - 8 - start, bar.height());
    if (room.width() > 0) {
        const QFont font = settings()->font();
        painter->setFont(font);
        painter->setPen(w->color(group, ColorRole::Foreground));
        const QString caption = QFontMetricsF(font).elidedText(w->caption(), Qt::ElideRight, room.width());
        painter->drawText(room, Qt::AlignVCenter | Qt::AlignLeft | Qt::TextSingleLine, caption);
    }
    m_left->paint(painter, repaintArea);
    m_right->paint(painter, repaintArea);
    painter->restore();
}

#include "decoration.moc"
#include "moc_decoration.cpp"
