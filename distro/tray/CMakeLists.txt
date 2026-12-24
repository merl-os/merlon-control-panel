# The names of the applications in the background, for the taskbar: see plugin.cpp.
add_library(plasmacenter_tray STATIC trayfilter.cpp trayicons.cpp traylist.cpp)
set_target_properties(plasmacenter_tray PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(plasmacenter_tray PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmacenter_tray PUBLIC Qt6::Core Qt6::DBus Qt6::Gui)

kcoreaddons_add_plugin(org.plasmacenter.tray
    SOURCES plugin.cpp
    INSTALL_NAMESPACE "plasma/applets"
)
target_link_libraries(org.plasmacenter.tray PRIVATE plasmacenter_tray Qt6::Qml KF6::CoreAddons)
# Where Plasma looks for the interface of a widget that is in a library.
file(GLOB tray_ui CONFIGURE_DEPENDS ui/*.qml ui/main.xml)
qt_add_resources(org.plasmacenter.tray tray_ui
    PREFIX "/qt/qml/plasma/applet/org/plasmacenter/tray"
    BASE ${CMAKE_CURRENT_SOURCE_DIR}/ui
    FILES ${tray_ui}
)
