# Sharing folders with other computers, with the accounts of this one: see README.md in this folder.
enable_language(C)
# It has its own texts, like the widgets.
remove_definitions(-DTRANSLATION_DOMAIN="plasmacenter")
add_definitions(-DTRANSLATION_DOMAIN="plasmacenter_sharing")
find_package(KF6 6.18 REQUIRED COMPONENTS KIO)
find_library(PAM_LIBRARY pam REQUIRED)
find_library(CRYPT_LIBRARY crypt REQUIRED)

add_library(pam_plasmacenter_sharing MODULE pam/pam_plasmacenter_sharing.c)
set_target_properties(pam_plasmacenter_sharing PROPERTIES PREFIX "" C_VISIBILITY_PRESET default)
target_link_libraries(pam_plasmacenter_sharing PRIVATE ${PAM_LIBRARY})
install(TARGETS pam_plasmacenter_sharing DESTINATION ${KDE_INSTALL_LIBDIR}/security COMPONENT distro EXCLUDE_FROM_ALL)

add_library(plasmacenter_sharing STATIC service/accounts.cpp service/network.cpp service/shares.cpp service/sharing.cpp)
target_include_directories(plasmacenter_sharing PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/service)
target_link_libraries(plasmacenter_sharing PUBLIC Qt6::Core Qt6::DBus Qt6::Network ${CRYPT_LIBRARY})
add_executable(plasmacenter-sharingd service/main.cpp)
target_link_libraries(plasmacenter-sharingd PRIVATE plasmacenter_sharing)
install(TARGETS plasmacenter-sharingd DESTINATION libexec COMPONENT distro EXCLUDE_FROM_ALL)

add_library(plasmacenter_sharing_dialog STATIC dialog/folder.cpp)
qt_add_qml_module(plasmacenter_sharing_dialog
    URI org.plasmacenter.sharing
    VERSION 1.0
    NO_PLUGIN
    QML_FILES dialog/Main.qml
    SOURCES dialog/folder.h
)
target_include_directories(plasmacenter_sharing_dialog PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/dialog)
target_link_libraries(plasmacenter_sharing_dialog PUBLIC Qt6::DBus Qt6::Gui Qt6::Quick KF6::I18n)
add_executable(plasmacenter-sharing dialog/main.cpp)
target_link_libraries(plasmacenter-sharing PRIVATE
    plasmacenter_sharing_dialog
    Qt6::QuickControls2 Qt6::Widgets KF6::CoreAddons KF6::I18n KF6::I18nQml KF6::IconThemes
)
install(TARGETS plasmacenter-sharing DESTINATION ${KDE_INSTALL_BINDIR} COMPONENT distro EXCLUDE_FROM_ALL)

# The same from a terminal, in Rust. The crates are those that Fedora packages, because it is built without network.
find_program(CARGO cargo REQUIRED)
set(CARGO_BUILD ${CMAKE_CURRENT_BINARY_DIR}/cargo)
file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/sharectl/Cargo.toml DESTINATION ${CARGO_BUILD})
file(CREATE_LINK ${CMAKE_CURRENT_SOURCE_DIR}/sharectl/src ${CARGO_BUILD}/src SYMBOLIC)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS sharectl/Cargo.toml)
set(CARGO_SOURCE --config "source.crates-io.replace-with='fedora'" --config "source.fedora.directory='/usr/share/cargo/registry'")
set(CARGO_OPTIONS --release --offline --quiet --manifest-path ${CARGO_BUILD}/Cargo.toml ${CARGO_SOURCE})
file(GLOB sharectl_sources CONFIGURE_DEPENDS sharectl/src/*.rs)
add_custom_command(OUTPUT ${CMAKE_BINARY_DIR}/bin/sharectl
    COMMAND ${CARGO} build ${CARGO_OPTIONS}
    COMMAND ${CMAKE_COMMAND} -E copy ${CARGO_BUILD}/target/release/sharectl ${CMAKE_BINARY_DIR}/bin/sharectl
    COMMAND ${CMAKE_CURRENT_SOURCE_DIR}/sharectl/licences.sh ${CARGO_BUILD} ${CMAKE_CURRENT_BINARY_DIR}/sharectl-crates.txt ${CARGO_SOURCE}
    DEPENDS ${sharectl_sources} sharectl/Cargo.toml
    COMMENT "Building sharectl"
    VERBATIM)
add_custom_target(sharectl ALL DEPENDS ${CMAKE_BINARY_DIR}/bin/sharectl)
install(PROGRAMS ${CMAKE_BINARY_DIR}/bin/sharectl DESTINATION ${KDE_INSTALL_BINDIR} COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/sharectl-crates.txt DESTINATION ${KDE_INSTALL_DATADIR}/licenses/plasmacenter-sharing COMPONENT distro EXCLUDE_FROM_ALL)
if(BUILD_TESTING)
    add_test(NAME sharectltest COMMAND ${CARGO} test ${CARGO_OPTIONS})
endif()

kcoreaddons_add_plugin(plasmacenter_sharingaction SOURCES action/sharingaction.cpp INSTALL_NAMESPACE "kf6/kfileitemaction")
target_link_libraries(plasmacenter_sharingaction PRIVATE KF6::KIOWidgets KF6::I18n)

# A service of the system cannot be anywhere else.
set(LIBEXEC /usr/libexec)
foreach(file plasmacenter-sharing.service org.plasmacenter.Sharing.service)
    configure_file(data/${file}.in ${file} @ONLY)
endforeach()
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/plasmacenter-sharing.service DESTINATION lib/systemd/system COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES ${CMAKE_CURRENT_BINARY_DIR}/org.plasmacenter.Sharing.service DESTINATION ${KDE_INSTALL_DATADIR}/dbus-1/system-services COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/org.plasmacenter.Sharing.conf DESTINATION ${KDE_INSTALL_DATADIR}/dbus-1/system.d COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/org.plasmacenter.sharing.policy DESTINATION ${KDE_INSTALL_DATADIR}/polkit-1/actions COMPONENT distro EXCLUDE_FROM_ALL)
install(FILES data/plasmacenter_sharing.cil DESTINATION ${KDE_INSTALL_DATADIR}/selinux/packages/targeted COMPONENT distro EXCLUDE_FROM_ALL)
