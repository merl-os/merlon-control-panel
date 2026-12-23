kcoreaddons_add_plugin(org.plasmacenter.decoration
    SOURCES button.cpp decoration.cpp
    INSTALL_NAMESPACE "org.kde.kdecoration3"
)
target_link_libraries(org.plasmacenter.decoration PRIVATE Qt6::Gui KF6::CoreAddons KF6::I18n KDecoration3::KDecoration)
