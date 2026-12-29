# The first boot assistant of the distribution. It takes the place of plasma-setup, which stays as its lifeline: see
# data/merlos-setup-session.
find_package(KF6 6.18 REQUIRED COMPONENTS Config I18n IconThemes)

# Its texts are in a catalogue of their own.
remove_definitions(-DTRANSLATION_DOMAIN="plasmacenter")
add_definitions(-DTRANSLATION_DOMAIN="merlos_setup")

# Everything but main(), so that the tests can use it too.
qt_add_library(merlos_setup_ui STATIC
    src/backdrop.cpp
    src/keyboards.cpp
    src/places.cpp
    src/setup.cpp
    src/username.cpp
)
file(GLOB pages RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS qml/*.qml)
file(GLOB art RELATIVE ${CMAKE_CURRENT_SOURCE_DIR} CONFIGURE_DEPENDS art/*.png art/*.svg)
set_source_files_properties(qml/Look.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(merlos_setup_ui
    URI org.merlos.setup
    VERSION 1.0
    NO_PLUGIN
    QML_FILES ${pages}
    RESOURCES ${art}
)
target_include_directories(merlos_setup_ui PUBLIC src)
target_link_libraries(merlos_setup_ui PUBLIC
    Qt6::DBus Qt6::Gui Qt6::Widgets Qt6::Qml Qt6::Quick Qt6::QuickControls2
    KF6::ConfigCore KF6::I18n KF6::I18nQml
)

add_executable(merlos-setup src/main.cpp)
target_link_libraries(merlos-setup PRIVATE merlos_setup_ui KF6::IconThemes)

# What needs permissions: it only knows how to do the first setup, once.
add_library(merlos_setup_helper STATIC src/helper/steps.cpp src/username.cpp)
target_include_directories(merlos_setup_helper PUBLIC src src/helper)
target_link_libraries(merlos_setup_helper PUBLIC Qt6::Core)
add_executable(merlos-setup-helper src/helper/main.cpp)
target_link_libraries(merlos-setup-helper PRIVATE merlos_setup_helper)

# Always in /usr/libexec, as those of the distribution: the session, polkit and the helper call each other by their path.
install(TARGETS merlos-setup merlos-setup-helper DESTINATION libexec COMPONENT distro EXCLUDE_FROM_ALL)
install(PROGRAMS data/merlos-setup-session data/merlos-first-session DESTINATION libexec COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/org.merlos.setup.policy DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/actions COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/50-merlos-setup.rules DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/rules.d COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/merlos-setup.conf DESTINATION lib/tmpfiles.d COMPONENT distro EXCLUDE_FROM_ALL)
install(DIRECTORY avatars/ DESTINATION ${KDE_INSTALL_DATADIR}/plasma/avatars/MerlOS COMPONENT distro EXCLUDE_FROM_ALL FILES_MATCHING PATTERN "*.png")
