ecm_add_tests(
    catalogtest.cpp
    navigatortest.cpp
    updatestest.cpp
    LINK_LIBRARIES plasmacenter_core Qt6::Test
)

target_compile_definitions(catalogtest PRIVATE ICONS_DIR="${CMAKE_SOURCE_DIR}/src/app/icons")
target_compile_definitions(catalogtest PRIVATE THEME_DIR="${CMAKE_BINARY_DIR}/distro/icons/PlasmaCenter")
add_dependencies(catalogtest distro_icons)

# A settings module that does what the test tells it to, to exercise ModulePage.
add_subdirectory(fakekcm EXCLUDE_FROM_ALL) # never installed

ecm_add_test(modulepagetest.cpp
    TEST_NAME modulepagetest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)
add_dependencies(modulepagetest kcm_fake kcm_fakepicky kcm_fakewidgets)
set_tests_properties(modulepagetest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

ecm_add_test(hostnametest.cpp
    TEST_NAME hostnametest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)
set_tests_properties(hostnametest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

ecm_add_test(taskmanagertest.cpp
    TEST_NAME taskmanagertest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)

ecm_add_test(updatenoticetest.cpp
    TEST_NAME updatenoticetest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)

ecm_add_test(taskbartest.cpp
    TEST_NAME taskbartest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)

ecm_add_test(traytest.cpp
    TEST_NAME traytest
    LINK_LIBRARIES plasmacenter_tray Qt6::Test
)
set_tests_properties(traytest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

ecm_add_test(sharingtest.cpp
    TEST_NAME sharingtest
    LINK_LIBRARIES plasmacenter_sharing plasmacenter_sharing_dialog KF6::I18n KF6::I18nQml Qt6::Test
)
set_tests_properties(sharingtest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

ecm_add_test(clipboardtest.cpp ${CMAKE_SOURCE_DIR}/distro/clipboard/copiedfiles.cpp ${CMAKE_SOURCE_DIR}/distro/clipboard/systemclipboard.cpp
    TEST_NAME clipboardtest
    LINK_LIBRARIES Qt6::Concurrent Qt6::Qml Qt6::Test KF6::GuiAddons
)
target_include_directories(clipboardtest PRIVATE ${CMAKE_SOURCE_DIR}/distro/clipboard)

# With the modules installed on the system. Skipped outside scripts/sandbox.sh.
ecm_add_test(realmodulestest.cpp
    TEST_NAME realmodulestest
    LINK_LIBRARIES plasmacenter_ui Qt6::Test
)
set_tests_properties(realmodulestest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

find_package(Python3 COMPONENTS Interpreter)
if(Python3_FOUND)
    add_test(NAME translations COMMAND Python3::Interpreter ${CMAKE_CURRENT_SOURCE_DIR}/translations.py)
endif()

ecm_add_test(setuphelpertest.cpp
    TEST_NAME setuphelpertest
    LINK_LIBRARIES merlos_setup_helper Qt6::Test
)
ecm_add_test(setuptest.cpp
    TEST_NAME setuptest
    LINK_LIBRARIES merlos_setup_ui Qt6::Test
)
target_compile_definitions(setuptest PRIVATE
    FAKE_NETWORKS="${CMAKE_CURRENT_SOURCE_DIR}/setup/FakeNetworks.qml"
    SETUP_PROGRAM="$<TARGET_FILE:merlos-setup>"
    SETUP_SESSION="${PROJECT_SOURCE_DIR}/distro/setup/data/merlos-setup-session"
)
add_dependencies(setuptest merlos-setup)
set_tests_properties(setuptest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

ecm_add_test(shutdowntest.cpp
    TEST_NAME shutdowntest
    LINK_LIBRARIES merlos_shutdown_ui Qt6::Test
)
set_tests_properties(shutdowntest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

# Not a test: scripts/desktop.sh opens it to see what happens with one that does not close.
add_executable(stubbornapp EXCLUDE_FROM_ALL stubbornapp.cpp)
target_link_libraries(stubbornapp PRIVATE Qt6::Widgets)
add_dependencies(shutdowntest stubbornapp)
