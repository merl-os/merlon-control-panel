#pragma once

#include <KDecoration3/Decoration>
#include <KDecoration3/DecorationButtonGroup>

/** Title bar of 32 pixels with the caption on the left, and a window with rounded corners. */
class Frame : public KDecoration3::Decoration
{
    Q_OBJECT

public:
    explicit Frame(QObject *parent = nullptr, const QVariantList &args = {});

    bool init() override;
    void paint(QPainter *painter, const QRectF &repaintArea) override;

private:
    void updateFrame();
    void updateShadow();
    void updateButtons();
    KDecoration3::BorderRadius corners() const;

    std::unique_ptr<KDecoration3::DecorationButtonGroup> m_left;
    std::unique_ptr<KDecoration3::DecorationButtonGroup> m_right;
};
