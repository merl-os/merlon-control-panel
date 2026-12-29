#pragma once

#include <QQuickImageProvider>

/** "image://backdrop/<address of a picture>": the picture, very out of focus. */
class Backdrop : public QQuickImageProvider
{
public:
    Backdrop();
    QImage requestImage(const QString &id, QSize *size, const QSize &requested) override;
};
