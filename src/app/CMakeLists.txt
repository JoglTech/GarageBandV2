# QML files live in sub-folders; generate qmldir files for them (Qt >= 6.8 policy).
if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_executable(ThomisGaragenBand WIN32 MACOSX_BUNDLE
    main.cpp
)

qt_add_qml_module(ThomisGaragenBand
    URI ThomisGaragenBand
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/components/IconButton.qml
        qml/components/Knob.qml
        qml/components/LcdDisplay.qml
        qml/components/DarkSlider.qml
        qml/components/ToggleSwitch.qml
        qml/components/SegmentedTabs.qml
        qml/panels/ControlBar.qml
        qml/panels/LibraryPanel.qml
        qml/panels/TracksArea.qml
        qml/panels/TrackHeader.qml
        qml/panels/SmartControls.qml
        qml/panels/TrackInspector.qml
        qml/panels/ControlsPage.qml
        qml/panels/EqPage.qml
        qml/panels/MasterPage.qml
        qml/panels/StatusToast.qml
        qml/dialogs/AppDialogs.qml
        qml/dialogs/ExportDialog.qml
        qml/dialogs/RegionGainDialog.qml
    SOURCES
        ui/ArrangementView.h ui/ArrangementView.cpp
        ui/EqCurveView.h ui/EqCurveView.cpp
        ui/IconItem.h ui/IconItem.cpp
        ui/KnobItem.h ui/KnobItem.cpp
        ui/LevelMeter.h ui/LevelMeter.cpp
        ui/QmlTypes.h
        ui/Theme.h
        ui/TimelineRuler.h ui/TimelineRuler.cpp
    RESOURCES
        icons/arm.svg
        icons/chevron-down.svg
        icons/chevron-left.svg
        icons/chevron-right.svg
        icons/close.svg
        icons/cycle.svg
        icons/eq.svg
        icons/forward.svg
        icons/library.svg
        icons/magnet.svg
        icons/metronome.svg
        icons/monitor.svg
        icons/mute.svg
        icons/play.svg
        icons/playhead.svg
        icons/plus.svg
        icons/power.svg
        icons/record.svg
        icons/rewind.svg
        icons/search.svg
        icons/smartcontrols.svg
        icons/solo.svg
        icons/stop.svg
        icons/tostart.svg
        icons/waveform.svg
        icons/appicon.png
)

# Application icon (trumpet). Regenerate with tools/generate_app_icons.py.
if(WIN32)
    target_sources(ThomisGaragenBand PRIVATE platform/windows/app.rc)
elseif(APPLE)
    set(GB_APP_ICON ${CMAKE_CURRENT_SOURCE_DIR}/platform/macos/AppIcon.icns)
    target_sources(ThomisGaragenBand PRIVATE ${GB_APP_ICON})
    set_source_files_properties(${GB_APP_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
endif()

target_include_directories(ThomisGaragenBand PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_CURRENT_SOURCE_DIR}/ui)
target_compile_definitions(ThomisGaragenBand PRIVATE GB_VERSION="${PROJECT_VERSION}")

target_link_libraries(ThomisGaragenBand PRIVATE
    gbcore
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Svg
)

gb_set_project_warnings(ThomisGaragenBand)

set_target_properties(ThomisGaragenBand PROPERTIES
    MACOSX_BUNDLE_GUI_IDENTIFIER org.thomisgaragenband.app
    MACOSX_BUNDLE_BUNDLE_NAME "Thomis GaragenBand"
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE_INFO_PLIST ${PROJECT_SOURCE_DIR}/cmake/Info.plist.in
    MACOSX_BUNDLE_ICON_FILE AppIcon
)

# ---- Deployment -------------------------------------------------------------
# `cmake --install` produces a self-contained app (macdeployqt / windeployqt run
# automatically through Qt's deploy script).
include(GNUInstallDirs)
install(TARGETS ThomisGaragenBand
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)

qt_generate_deploy_qml_app_script(
    TARGET ThomisGaragenBand
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# windeployqt only handles Qt; ship the FFmpeg DLLs (and their codec DLLs) as well.
# On macOS macdeployqt already copies the FFmpeg dylibs into the bundle.
if(WIN32 AND GBFFmpeg_FOUND)
    file(GLOB GB_FFMPEG_DLLS "${FFmpeg_INCLUDE_DIR}/../bin/*.dll")
    install(FILES ${GB_FFMPEG_DLLS} DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
