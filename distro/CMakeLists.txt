# What the distribution puts on top of Fedora: not part of a normal installation.
#   DESTDIR=<folder> cmake --install build --prefix /usr --component distro
install(DIRECTORY rootfs/usr/ DESTINATION . COMPONENT distro EXCLUDE_FROM_ALL)
install(DIRECTORY rootfs/etc/ DESTINATION /etc COMPONENT distro EXCLUDE_FROM_ALL)
# Pieces that several widgets use: a package cannot take them from another one.
foreach(widget clipboard notifications quicksettings)
    install(DIRECTORY widgets/ DESTINATION ${KDE_INSTALL_DATADIR}/plasma/plasmoids/org.plasmacenter.${widget}/contents/ui COMPONENT distro EXCLUDE_FROM_ALL)
endforeach()

find_package(Python3 REQUIRED COMPONENTS Interpreter)
file(GLOB icon_sources CONFIGURE_DEPENDS icons/fluent/*.svg icons/own/*/*.svg)
add_custom_command(OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/icons.stamp
    COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/icons/make.py ${CMAKE_CURRENT_BINARY_DIR}/icons
    COMMAND ${CMAKE_COMMAND} -E touch ${CMAKE_CURRENT_BINARY_DIR}/icons.stamp
    DEPENDS icons/make.py icons/icons.map icons/LICENSE ${icon_sources}
    COMMENT "Making the icon themes"
    VERBATIM)
add_custom_target(distro_icons ALL DEPENDS ${CMAKE_CURRENT_BINARY_DIR}/icons.stamp)
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/icons/ DESTINATION ${KDE_INSTALL_ICONDIR} COMPONENT distro EXCLUDE_FROM_ALL)
# The menu's own icon, for whoever changes the theme.
install(FILES icons/own/apps/start-here-plasmacenter.svg DESTINATION ${KDE_INSTALL_ICONDIR}/hicolor/scalable/apps COMPONENT distro EXCLUDE_FROM_ALL)

find_package(KDecoration3 6.4 QUIET)
if(TARGET KDecoration3::KDecoration)
    add_subdirectory(decoration)
endif()
add_subdirectory(clipboard)
add_subdirectory(setup)
add_subdirectory(tray)
add_subdirectory(sharing)
add_subdirectory(shutdown)
