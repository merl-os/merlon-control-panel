#pragma once

#include <QObject>
#include <QStringList>
#include <qqmlregistration.h>

/** One of the files that are copied or, when they are many, all those of the same kind. */
struct CopiedGroup {
    Q_GADGET
    QML_VALUE_TYPE(copiedGroup)
    Q_PROPERTY(CopiedGroup::Kind kind MEMBER kind)
    Q_PROPERTY(int count MEMBER count)
    Q_PROPERTY(QString url MEMBER url)
    Q_PROPERTY(QStringList names MEMBER names)
    Q_PROPERTY(int inside MEMBER inside)
    Q_PROPERTY(qint64 size MEMBER size)
public:
    /** In the order in which they are shown. */
    enum Kind {
        Folder,
        Image,
        Video,
        Audio,
        Document,
        Archive,
        File,
        Link,
    };
    Q_ENUM(Kind)

    Kind kind = File;
    int count = 0;
    /** Of the first one. */
    QString url;
    /** Of the first ones: no more would fit. */
    QStringList names;
    // When it is only one, and -1 if it is not known.
    /** What a folder has in it. */
    int inside = -1;
    /** Of a file, in bytes. */
    qint64 size = -1;

    bool operator==(const CopiedGroup &) const = default;
};

// For the names of the kinds in QML: those of a value type start in lower case.
namespace CopiedGroupKinds
{
Q_NAMESPACE
QML_FOREIGN_NAMESPACE(CopiedGroup)
QML_NAMED_ELEMENT(CopiedGroup)
}

/** The files that are copied, put together by kind. It looks at the disk, which may be slow or be on the network: in another thread. */
class CopiedFiles : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QStringList urls READ urls WRITE setUrls NOTIFY urlsChanged)
    /** The rest is from the previous ones until this changes. */
    Q_PROPERTY(QList<CopiedGroup> groups READ groups NOTIFY groupsChanged)
    Q_PROPERTY(int folders READ folders NOTIFY groupsChanged)
    Q_PROPERTY(int links READ links NOTIFY groupsChanged)
    /** Those that are neither. */
    Q_PROPERTY(int files READ files NOTIFY groupsChanged)
public:
    using QObject::QObject;

    /** Up to this many, each one is shown. */
    static constexpr int s_apart = 3;
    static QList<CopiedGroup> groupsOf(const QStringList &urls);

    QStringList urls() const;
    void setUrls(const QStringList &urls);
    QList<CopiedGroup> groups() const;
    int folders() const;
    int links() const;
    int files() const;

Q_SIGNALS:
    void urlsChanged();
    void groupsChanged();

private:
    int countOf(CopiedGroup::Kind kind) const;

    QStringList m_urls;
    QList<CopiedGroup> m_groups;
    /** Which is the last question, as the answers may come in another order. */
    int m_asked = 0;
};
