ecm_add_tests(
    catalogtest.cpp
    navigatortest.cpp
    LINK_LIBRARIES plasmacenter_core Qt6::Test
)

# A settings module that does what the test tells it to, to exercise ModulePage.
add_subdirectory(fakekcm EXCLUDE_FROM_ALL) # never installed

ecm_add_test(modulepagetest.cpp ${CMAKE_SOURCE_DIR}/src/app/modulepage.cpp
    TEST_NAME modulepagetest
    LINK_LIBRARIES plasmacenter_core plasmacenter_skin Qt6::Test Qt6::Widgets Qt6::Quick Qt6::QuickWidgets KF6::I18n KF6::I18nQml KF6::KCMUtils KF6::KCMUtilsQuick
)
target_include_directories(modulepagetest PRIVATE ${CMAKE_SOURCE_DIR}/src/app)
add_dependencies(modulepagetest kcm_fake kcm_fakepicky kcm_fakewidgets)
set_tests_properties(modulepagetest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software")

# With the modules installed on the system. Skipped outside scripts/sandbox.sh.
ecm_add_test(realmodulestest.cpp ${CMAKE_SOURCE_DIR}/src/app/modulepage.cpp
    TEST_NAME realmodulestest
    LINK_LIBRARIES plasmacenter_core plasmacenter_skin Qt6::Test Qt6::Widgets Qt6::Quick Qt6::QuickControls2 Qt6::QuickWidgets KF6::I18n KF6::I18nQml KF6::KCMUtils KF6::KCMUtilsQuick
)
target_include_directories(realmodulestest PRIVATE ${CMAKE_SOURCE_DIR}/src/app)
set_tests_properties(realmodulestest PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
