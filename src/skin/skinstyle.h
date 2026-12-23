#pragma once

#include <QProxyStyle>

/**
 * Windows 11 look for everything drawn by Qt's style: the QtWidgets modules and also, in the
 * QML ones, the controls that KDE's desktop style paints with it (buttons, combo boxes, text
 * fields...). Sizes and behaviour are still those of the user's own style.
 */
class SkinStyle : public QProxyStyle
{
    Q_OBJECT
public:
    /** Sets it as the application's style, on top of the current one. */
    static void install();

    /** Check boxes with this property set are drawn as switches. */
    static constexpr auto s_switchProperty = "_plasmacenter_switch";

    void drawPrimitive(PrimitiveElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawControl(ControlElement element, const QStyleOption *option, QPainter *painter, const QWidget *widget) const override;
    void drawComplexControl(ComplexControl control, const QStyleOptionComplex *option, QPainter *painter, const QWidget *widget) const override;
    QRect subControlRect(ComplexControl control, const QStyleOptionComplex *option, SubControl subControl, const QWidget *widget) const override;
    QRect subElementRect(SubElement element, const QStyleOption *option, const QWidget *widget) const override;
    QSize sizeFromContents(ContentsType type, const QStyleOption *option, const QSize &contents, const QWidget *widget) const override;
    int styleHint(StyleHint hint, const QStyleOption *option, const QWidget *widget, QStyleHintReturn *result) const override;
    int pixelMetric(PixelMetric metric, const QStyleOption *option, const QWidget *widget) const override;
    using QProxyStyle::polish;
    void polish(QWidget *widget) override;

private:
    using QProxyStyle::QProxyStyle;
};
