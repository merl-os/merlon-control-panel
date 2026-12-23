#pragma once

#include "modulecatalog.h"
#include "navigator.h"
#include "systeminfo.h"

#include <qqml.h>

/** What our QML files get from C++. All of it has to outlive the QML engines. */
struct Singletons {
    explicit Singletons(QList<Module> modules)
        : catalog(std::move(modules))
    {
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Catalog", &catalog);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Navigator", &navigator);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "SystemInfo", &systemInfo);
    }

    ModuleCatalog catalog;
    Navigator navigator{&catalog};
    SystemInfo systemInfo;
};
