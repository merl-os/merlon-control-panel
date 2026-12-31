# What closes the session when signing out, restarting or shutting down: it takes the place of plasma-shutdown, and shows the
# applications that do not let it end. See “Signing out and shutting down” in distro/README.md.
find_package(KF6 6.18 REQUIRED COMPONENTS Config I18n Service)
# The protocols of Wayland are in C.
enable_language(C)
find_package(LayerShellQt REQUIRED)
find_package(PlasmaWaylandProtocols REQUIRED)
find_package(Qt6 REQUIRED COMPONENTS WaylandClient)
find_package(Wayland REQUIRED COMPONENTS Client)

# Its texts are in a catalogue of their own.
remove_definitions(-DTRANSLATION_DOMAIN="plasmacenter")
add_definitions(-DTRANSLATION_DOMAIN="merlos_shutdown")

# Everything but main(), so that the tests can use it too.
qt_add_library(merlos_shutdown_ui STATIC
    src/apps.cpp
    src/inhibitors.cpp
    src/saver.cpp
    src/screens.cpp
    src/shutdown.cpp
    src/windows.h
)
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
qt_add_qml_module(merlos_shutdown_ui
    URI org.merlos.shutdown
    VERSION 1.0
    NO_PLUGIN
    QML_FILES ${pages}
)
target_include_directories(merlos_shutdown_ui PUBLIC src)
target_link_libraries(merlos_shutdown_ui PUBLIC
    Qt6::DBus Qt6::Gui Qt6::Qml Qt6::Quick
    KF6::ConfigCore KF6::I18n KF6::I18nQml KF6::Service
    LayerShellQt::Interface
)

# The windows of KWin. Apart from the module of QML: that of Fedora lacks the metatypes of Qt6::WaylandClient, which only a module asks for.
add_library(merlos_shutdown_windows STATIC src/plasmawindows.cpp)
target_include_directories(merlos_shutdown_windows PUBLIC src)
target_link_libraries(merlos_shutdown_windows PUBLIC Qt6::Gui PRIVATE KF6::I18n Qt6::WaylandClient Wayland::Client)
qt_generate_wayland_protocol_client_sources(merlos_shutdown_windows
    PRIVATE_CODE
    FILES ${PLASMA_WAYLAND_PROTOCOLS_DIR}/plasma-window-management.xml
)

add_executable(merlos-shutdown src/main.cpp)
target_link_libraries(merlos-shutdown PRIVATE merlos_shutdown_windows merlos_shutdown_ui KF6::IconThemes Qt6::Widgets)

# Always in /usr/libexec, as those of the distribution: they are called by their path.
install(TARGETS merlos-shutdown DESTINATION libexec COMPONENT distro EXCLUDE_FROM_ALL)
install(PROGRAMS data/merlos-shutdown-service DESTINATION libexec COMPONENT distro EXCLUDE_FROM_ALL)
# KWin only tells which windows there are to the program that is named in a file like this one.
install(FILES data/org.merlos.shutdown.desktop DESTINATION ${KDE_INSTALL_APPDIR} COMPONENT distro EXCLUDE_FROM_ALL)
