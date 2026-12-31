# Everything but main(), so that the tests can use it too.
qt_add_library(plasmacenter_ui STATIC
    companions.cpp
    hardwarewatcher.cpp
    mainwindow.cpp
    modulepage.cpp
    systeminfo.cpp
    taskbar.cpp
    taskmanager.cpp
    updatenotice.cpp
)
file(GLOB icons RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS icons/*.svg)
qt_add_qml_module(plasmacenter_ui
    URI org.plasmacenter.ui
    VERSION 1.0
    NO_PLUGIN
    QML_FILES
        qml/ChoiceRow.qml
        qml/DeviceCard.qml
        qml/ExpandingCard.qml
        qml/FirmwareDialog.qml
        qml/Glyph.qml
        qml/ModuleHeader.qml
        qml/ModuleNavigation.qml
        qml/PageDialog.qml
        qml/PageTitle.qml
        qml/Pages.qml
        qml/RenameDialog.qml
        qml/SettingRow.qml
        qml/SettingsCard.qml
        qml/Sidebar.qml
        qml/SidebarItem.qml
        qml/SpecsCard.qml
        qml/StatusTile.qml
        qml/TaskbarPanel.qml
        qml/UpdateItem.qml
        qml/UpdatePanel.qml
        qml/VersionsCard.qml
    RESOURCES
        ${icons}
)
target_include_directories(plasmacenter_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmacenter_ui PUBLIC
    plasmacenter_core plasmacenter_skin
    Qt6::Network Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2 Qt6::QuickWidgets
    KF6::I18n KF6::I18nQml KF6::KCMUtils KF6::KCMUtilsCore KF6::KCMUtilsQuick
)

add_executable(plasmacenter main.cpp)
target_link_libraries(plasmacenter PRIVATE plasmacenter_ui KF6::Crash KF6::DBusAddons KF6::IconThemes)
install(TARGETS plasmacenter ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(FILES ${PROJECT_SOURCE_DIR}/LICENSE DESTINATION ${KDE_INSTALL_DATADIR}/licenses/plasmacenter)
# The licence of the icons asks for it to go with every copy.
install(FILES icons/LICENSE DESTINATION ${KDE_INSTALL_DATADIR}/licenses/plasmacenter RENAME fluentui-system-icons.txt)
