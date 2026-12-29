#include "systemclipboard.h"

#include <KSystemClipboard>

#include <QMimeData>

#include <algorithm>

using namespace Qt::StringLiterals;

SystemClipboard::SystemClipboard(QObject *parent)
    : QObject(parent)
{
    connect(KSystemClipboard::instance(), &KSystemClipboard::changed, this, [this](QClipboard::Mode mode) {
        if (mode == QClipboard::Clipboard) {
            Q_EMIT changed();
        }
    });
}

SystemClipboard::Kind SystemClipboard::kindOf(const QStringList &formats)
{
    const auto has = [&formats](QLatin1StringView start) {
        return std::ranges::any_of(formats, [start](const QString &format) {
            return format.startsWith(start);
        });
    };
    if (formats.isEmpty()) {
        return Empty;
    }
    if (has("x-kde-passwordManagerHint"_L1)) {
        return Password;
    }
    if (has("text/uri-list"_L1)) {
        return Files;
    }
    // An office application also gives a picture of the text.
    if (has("text/plain"_L1)) {
        return Text;
    }
    // And a browser, the code of the page that the image was in.
    if (has("image/"_L1) || has("application/x-qt-image"_L1)) {
        return Image;
    }
    return has("text/"_L1) ? Text : Other;
}

SystemClipboard::Kind SystemClipboard::kind() const
{
    const QMimeData *data = this->data();
    return data ? kindOf(data->formats()) : Empty;
}

QString SystemClipboard::text() const
{
    const QMimeData *data = this->data();
    return !data ? QString() : data->hasText() ? data->text() : data->html();
}

QImage SystemClipboard::image() const
{
    const QMimeData *data = this->data();
    return data ? data->imageData().value<QImage>() : QImage();
}

QStringList SystemClipboard::urls() const
{
    const QMimeData *data = this->data();
    return data ? QUrl::toStringList(data->urls(), QUrl::FullyEncoded) : QStringList();
}

void SystemClipboard::clear()
{
    KSystemClipboard::instance()->setMimeData(new QMimeData, QClipboard::Clipboard);
}

const QMimeData *SystemClipboard::data() const
{
    return KSystemClipboard::instance()->mimeData(QClipboard::Clipboard);
}

#include "moc_systemclipboard.cpp"
