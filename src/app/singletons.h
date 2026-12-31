#pragma once

#include "companions.h"
#include "hostname.h"
#include "modulecatalog.h"
#include "navigator.h"
#include "systeminfo.h"
#include "taskbar.h"
#include "taskmanager.h"
#include "updates.h"

#include <qqml.h>

/** What our QML files get from C++. All of it has to outlive the QML engines. */
struct Singletons {
    explicit Singletons(QList<Module> modules)
        : catalog(std::move(modules))
    {
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Catalog", &catalog);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Navigator", &navigator);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "SystemInfo", &systemInfo);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Updates", &updates);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Store", &store);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "HostName", &hostName);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "TaskManager", &taskManager);
        qmlRegisterSingletonInstance("org.plasmacenter.core", 1, 0, "Taskbar", &taskbar);
    }

    ModuleCatalog catalog;
    Navigator navigator{&catalog};
    SystemInfo systemInfo;
    Store store;
    Updates updates{store.library().isEmpty()};
    HostName hostName;
    TaskManager taskManager;
    Taskbar taskbar;
};
