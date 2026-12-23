# Everything but main(), so that the tests can use it too.
qt_add_library(plasmacenter_ui STATIC
    hardwarewatcher.cpp
    mainwindow.cpp
    modulepage.cpp
    systeminfo.cpp
)
qt_add_qml_module(plasmacenter_ui
    URI org.plasmacenter.ui
    VERSION 1.0
    NO_PLUGIN
    QML_FILES
        qml/DeviceCard.qml
        qml/ModuleHeader.qml
        qml/ModuleNavigation.qml
        qml/PageTitle.qml
        qml/Pages.qml
        qml/SettingsCard.qml
        qml/Sidebar.qml
        qml/SidebarItem.qml
        qml/SpecsCard.qml
)
target_include_directories(plasmacenter_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmacenter_ui PUBLIC
    plasmacenter_core plasmacenter_skin
    Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::QuickWidgets
    KF6::I18n KF6::I18nQml KF6::KCMUtils KF6::KCMUtilsCore KF6::KCMUtilsQuick
)

add_executable(plasmacenter main.cpp)
target_link_libraries(plasmacenter PRIVATE plasmacenter_ui KF6::Crash KF6::DBusAddons KF6::IconThemes)
install(TARGETS plasmacenter ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
