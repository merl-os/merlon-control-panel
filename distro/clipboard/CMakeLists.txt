# What the widget of the clipboard cannot know from QML. Its interface is in rootfs, like that of the others.
ecm_add_qml_module(plasmacenter_clipboard
    URI org.plasmacenter.clipboard
    VERSION 1.0
    GENERATE_PLUGIN_SOURCE
)
target_sources(plasmacenter_clipboard PRIVATE copiedfiles.cpp copiedfiles.h systemclipboard.cpp systemclipboard.h)
target_link_libraries(plasmacenter_clipboard PRIVATE Qt6::Concurrent Qt6::Gui Qt6::Qml KF6::GuiAddons)
ecm_finalize_qml_module(plasmacenter_clipboard)
