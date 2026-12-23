add_library(plasmacenter_core STATIC
    hostname.cpp
    modulecatalog.cpp
    navigator.cpp
    sections.cpp
    updates.cpp
    updatesource.cpp
)
target_include_directories(plasmacenter_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmacenter_core PUBLIC Qt6::Core Qt6::DBus KF6::CoreAddons KF6::ConfigCore KF6::I18n)
