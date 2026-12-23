kcmutils_add_qml_kcm(kcm_fake SOURCES fakekcm.cpp INSTALL_NAMESPACE "plasmacenter_test" DISABLE_DESKTOP_FILE_GENERATION)
target_link_libraries(kcm_fake PRIVATE KF6::KCMUtilsQuick)

kcoreaddons_add_plugin(kcm_fakewidgets SOURCES fakewidgetskcm.cpp INSTALL_NAMESPACE "plasmacenter_test")
target_link_libraries(kcm_fakewidgets PRIVATE KF6::KCMUtils)
add_subdirectory(picky)
