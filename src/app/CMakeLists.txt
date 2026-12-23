add_executable(plasmacenter
    hardwarewatcher.cpp
    main.cpp
    mainwindow.cpp
    modulepage.cpp
    systeminfo.cpp
)
qt_add_qml_module(plasmacenter
    URI org.plasmacenter.ui
    VERSION 1.0
    QML_FILES
        qml/DeviceCard.qml
        qml/HideModuleTitle.qml
        qml/ModuleHeader.qml
        qml/PageTitle.qml
        qml/Pages.qml
        qml/SettingsCard.qml
        qml/Sidebar.qml
        qml/SidebarItem.qml
        qml/SpecsCard.qml
)
target_link_libraries(plasmacenter PRIVATE
    plasmacenter_core plasmacenter_skin
    Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::QuickWidgets
    KF6::Crash KF6::DBusAddons KF6::I18nQml KF6::IconThemes KF6::KCMUtils KF6::KCMUtilsCore KF6::KCMUtilsQuick
)
install(TARGETS plasmacenter ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
