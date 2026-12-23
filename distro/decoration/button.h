#pragma once

#include <KDecoration3/DecorationButton>

/** Button of the title bar: a thin glyph that fills a wide area when the pointer is over it. */
class Button : public KDecoration3::DecorationButton
{
    Q_OBJECT

public:
    explicit Button(QObject *parent, const QVariantList &args);
    Button(KDecoration3::DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent = nullptr);
    /** For KDecoration3::DecorationButtonGroup. */
    static KDecoration3::DecorationButton *create(KDecoration3::DecorationButtonType type, KDecoration3::Decoration *decoration, QObject *parent);

    void paint(QPainter *painter, const QRectF &repaintArea) override;
    QSizeF preferredSize(qreal barHeight) const;

private:
    void paintGlyph(QPainter *painter, const QRectF &box, qreal pixel) const;
};
