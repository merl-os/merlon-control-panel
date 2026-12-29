#include "backdrop.h"

#include <QImageReader>
#include <QUrl>

Backdrop::Backdrop()
    : QQuickImageProvider(QQuickImageProvider::Image)
{
}

QImage Backdrop::requestImage(const QString &id, QSize *size, const QSize &)
{
    QImageReader reader(QUrl(QUrl::fromPercentEncoding(id.toUtf8())).toLocalFile());
    // A JPEG is read at that size: 4K would take a second.
    reader.setScaledSize(reader.size().scaled(480, 480, Qt::KeepAspectRatio));
    QImage picture = reader.read();
    if (picture.isNull()) {
        picture = QImage(2, 2, QImage::Format_RGB32);
        picture.fill(Qt::transparent);
    }
    const QSize whole(480, qMax(1, 480 * picture.height() / picture.width()));
    // Each time smaller and back: after a few, it is as soft as a real blur.
    for (const int width : {60, 40, 30, 24}) {
        picture = picture.scaled(width, qMax(1, width * whole.height() / whole.width()), Qt::IgnoreAspectRatio, Qt::SmoothTransformation)
                      .scaled(whole, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    }
    *size = picture.size();
    return picture;
}
