#pragma once

#include <QQmlAbstractUrlInterceptor>

/**
 * Gives Plasma's QML modules the look of Windows 11 without touching them: when an engine
 * with this interceptor asks for one of the KDE components that draw forms, lists or check
 * boxes, it gets the one with the same interface from org.plasmacenter.skin.
 *
 * The replacements keep the URL of the original, so they must import this module to use
 * other components of it.
 *
 * What it does not know is loaded as usual, so if KDE moves a component, that component
 * just goes back to its original look.
 */
class Skin : public QQmlAbstractUrlInterceptor
{
public:
    QUrl intercept(const QUrl &url, DataType type) override;
};
