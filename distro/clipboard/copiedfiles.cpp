#include "copiedfiles.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QFuture>
#include <QMimeDatabase>
#include <QUrl>
#include <QtConcurrentRun>

#include <map>

using namespace Qt::StringLiterals;

namespace
{
constexpr int s_names = 5;

CopiedGroup::Kind kindOf(const QMimeType &type)
{
    const QString icon = type.genericIconName();
    if (icon.startsWith("image-"_L1)) {
        return CopiedGroup::Image;
    }
    if (icon.startsWith("video-"_L1)) {
        return CopiedGroup::Video;
    }
    if (icon.startsWith("audio-"_L1)) {
        return CopiedGroup::Audio;
    }
    if (icon.startsWith("package-"_L1)) {
        return CopiedGroup::Archive;
    }
    if (icon.startsWith("x-office-"_L1) || icon == "text-x-generic"_L1) {
        return CopiedGroup::Document;
    }
    return CopiedGroup::File;
}

CopiedGroup single(const QString &address, const QMimeDatabase &types)
{
    const QUrl url(address);
    CopiedGroup one;
    one.count = 1;
    one.url = address;
    if (url.scheme().startsWith("http"_L1) || url.scheme() == "mailto"_L1) {
        one.kind = CopiedGroup::Link;
        one.names = {address};
        return one;
    }
    const QString name = url.adjusted(QUrl::StripTrailingSlash).fileName();
    one.names = {name.isEmpty() ? url.toDisplayString(QUrl::PreferLocalFile) : name};
    const QFileInfo file(url.toLocalFile());
    if (url.isLocalFile() && file.isDir()) {
        one.kind = CopiedGroup::Folder;
        return one;
    }
    // Only by its name: reading a little of each one would take long.
    if (const QList<QMimeType> possible = types.mimeTypesForFileName(name); !possible.isEmpty()) {
        one.kind = kindOf(possible.first());
    }
    if (url.isLocalFile() && file.exists()) {
        one.size = file.size();
    }
    return one;
}
}

QList<CopiedGroup> CopiedFiles::groupsOf(const QStringList &urls)
{
    const QMimeDatabase types;
    if (urls.size() <= s_apart) {
        QList<CopiedGroup> all;
        for (const QString &url : urls) {
            CopiedGroup one = single(url, types);
            if (one.kind == CopiedGroup::Folder && QUrl(url).isLocalFile()) {
                QDirIterator inside(QUrl(url).toLocalFile(), QDir::AllEntries | QDir::NoDotAndDotDot);
                for (one.inside = 0; inside.hasNext(); inside.next()) {
                    ++one.inside;
                }
            }
            all << one;
        }
        return all;
    }
    std::map<CopiedGroup::Kind, CopiedGroup> kinds;
    for (const QString &url : urls) {
        const CopiedGroup one = single(url, types);
        const auto [group, first] = kinds.try_emplace(one.kind, one);
        if (first) {
            continue;
        }
        CopiedGroup &all = group->second;
        ++all.count;
        all.size = -1;
        if (all.names.size() < s_names) {
            all.names += one.names;
        }
    }
    QList<CopiedGroup> all;
    for (const auto &[kind, group] : kinds) {
        all << group;
    }
    return all;
}

QStringList CopiedFiles::urls() const
{
    return m_urls;
}

void CopiedFiles::setUrls(const QStringList &urls)
{
    if (urls == m_urls) {
        return;
    }
    m_urls = urls;
    Q_EMIT urlsChanged();
    QtConcurrent::run(&CopiedFiles::groupsOf, urls).then(this, [this, asked = ++m_asked](const QList<CopiedGroup> &groups) {
        if (asked == m_asked) {
            m_groups = groups;
            Q_EMIT groupsChanged();
        }
    });
}

QList<CopiedGroup> CopiedFiles::groups() const
{
    return m_groups;
}

int CopiedFiles::folders() const
{
    return countOf(CopiedGroup::Folder);
}

int CopiedFiles::links() const
{
    return countOf(CopiedGroup::Link);
}

int CopiedFiles::files() const
{
    int count = 0;
    for (const CopiedGroup &group : m_groups) {
        count += group.count;
    }
    return count - folders() - links();
}

int CopiedFiles::countOf(CopiedGroup::Kind kind) const
{
    int count = 0;
    for (const CopiedGroup &group : m_groups) {
        count += group.kind == kind ? group.count : 0;
    }
    return count;
}

#include "moc_copiedfiles.cpp"
