#pragma once

#include "modulecatalog.h"

#include <QJsonObject>

/** Builds module metadata like that of a real KCM, without needing any installed. */
inline KPluginMetaData fakeMetaData(const QString &id, const QString &name, QJsonObject extra = {}, QJsonObject plugin = {})
{
    plugin[QStringLiteral("Id")] = id;
    plugin[QStringLiteral("Name")] = name;
    extra[QStringLiteral("KPlugin")] = plugin;
    return KPluginMetaData(extra, id);
}

inline Module fakeModule(const QString &id, const QString &name, const QJsonObject &extra = {})
{
    return Module::fromMetaData(fakeMetaData(id, name, extra), QStringLiteral("wayland")).value();
}
