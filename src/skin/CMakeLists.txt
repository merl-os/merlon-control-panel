add_library(plasmacenter_skin STATIC formcards.cpp skin.cpp skinstyle.cpp)
set_source_files_properties(FormTools.qml SkinTools.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(plasmacenter_skin
    URI org.plasmacenter.skin
    VERSION 1.0
    OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/qml/org/plasmacenter/skin
    NO_PLUGIN
    QML_FILES
        AbstractApplicationHeader.qml
        AbstractKCM.qml
        Card.qml
        CheckIndicator.qml
        Form.qml
        FormEntry.qml
        FormGroup.qml
        FormLayout.qml
        FormSeparator.qml
        FormTools.qml
        InlineViewHeader.qml
        ListItemBackground.qml
        ListSectionHeader.qml
        ScrollBar.qml
        ScrollView.qml
        SimpleKCM.qml
        SkinTools.qml
        Slider.qml
        SwitchIndicator.qml
        SwitchTrack.qml
    RESOURCES
        original/kcmutils/qmldir
        original/kirigami/controls/qmldir
)
target_include_directories(plasmacenter_skin PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(plasmacenter_skin PUBLIC Qt6::Qml Qt6::Quick Qt6::QuickWidgets Qt6::Widgets)
