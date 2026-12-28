cmake_minimum_required(VERSION 3.21)
project(GoldSrcSpr VERSION 1.0.0 LANGUAGES CXX)

if(WIN32)
    enable_language(RC)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets)

set(SOURCES
    src/main.cpp
    src/i18n.cpp src/i18n.h
    src/langmaker.cpp src/langmaker.h
    resources.qrc
    src/sprformat.cpp src/sprformat.h
    src/spritecompiler.cpp src/spritecompiler.h
    src/gifencoder.cpp src/gifencoder.h
    src/exporters.cpp src/exporters.h
    src/pakarchive.cpp src/pakarchive.h
    src/previewcanvas.cpp src/previewcanvas.h
    src/previewdialog.cpp src/previewdialog.h
    src/palettedialog.cpp src/palettedialog.h
    src/aboutdialog.cpp src/aboutdialog.h
    src/configdialog.cpp src/configdialog.h
    src/exportbmpdialog.cpp src/exportbmpdialog.h
    src/compilewizard.cpp src/compilewizard.h
    src/pakform.cpp src/pakform.h
    src/splashscreen.cpp src/splashscreen.h
    src/progressform.cpp src/progressform.h
    src/mainwindow.cpp src/mainwindow.h
)

if(WIN32)
    add_executable(GoldSrcSpr WIN32 ${SOURCES} GoldSrcSpr.rc)
else()
    add_executable(GoldSrcSpr ${SOURCES})
endif()

target_link_libraries(GoldSrcSpr PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)

if(WIN32)
    if(TARGET Qt6::EntryPoint)
        target_link_libraries(GoldSrcSpr PRIVATE Qt6::EntryPoint)
    endif()
    target_link_libraries(GoldSrcSpr PRIVATE shell32)
endif()

# Link the MinGW runtime statically and, when building against a static Qt kit,
# import the required Qt plugins directly into the executable.
function(goldsrc_configure_target target)
    if(MINGW)
        target_link_options(${target} PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    if(WIN32)
        get_target_property(_qt_core_type Qt6::Core TYPE)
        if(_qt_core_type STREQUAL "STATIC_LIBRARY")
            qt_import_plugins(${target} INCLUDE
                Qt6::QWindowsIntegrationPlugin
                Qt6::QOffscreenIntegrationPlugin
                Qt6::QGifPlugin)
        endif()
    endif()
endfunction()

goldsrc_configure_target(GoldSrcSpr)

# Create an external language folder next to the executable.
add_custom_command(TARGET GoldSrcSpr POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:GoldSrcSpr>/lang"
    COMMENT "Preparing lang folder"
)

install(TARGETS GoldSrcSpr RUNTIME DESTINATION .)

# Core format/encoder self-test (console executable).
add_executable(core_test
    tests/core_test.cpp
    src/sprformat.cpp src/sprformat.h
    src/spritecompiler.cpp src/spritecompiler.h
    src/gifencoder.cpp src/gifencoder.h
    src/exporters.cpp src/exporters.h
    src/pakarchive.cpp src/pakarchive.h
)
target_link_libraries(core_test PRIVATE Qt6::Core Qt6::Gui)
target_include_directories(core_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
goldsrc_configure_target(core_test)

# GUI smoke test which drives all windows and stores screenshots.
add_executable(ui_smoke
    tests/ui_smoke.cpp
    resources.qrc
    src/i18n.cpp src/i18n.h
    src/langmaker.cpp src/langmaker.h
    src/sprformat.cpp src/sprformat.h
    src/spritecompiler.cpp src/spritecompiler.h
    src/gifencoder.cpp src/gifencoder.h
    src/exporters.cpp src/exporters.h
    src/pakarchive.cpp src/pakarchive.h
    src/previewcanvas.cpp src/previewcanvas.h
    src/previewdialog.cpp src/previewdialog.h
    src/palettedialog.cpp src/palettedialog.h
    src/aboutdialog.cpp src/aboutdialog.h
    src/configdialog.cpp src/configdialog.h
    src/exportbmpdialog.cpp src/exportbmpdialog.h
    src/compilewizard.cpp src/compilewizard.h
    src/pakform.cpp src/pakform.h
    src/splashscreen.cpp src/splashscreen.h
    src/progressform.cpp src/progressform.h
    src/mainwindow.cpp src/mainwindow.h
)
target_link_libraries(ui_smoke PRIVATE Qt6::Core Qt6::Gui Qt6::Widgets)
target_include_directories(ui_smoke PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
if(WIN32)
    target_link_libraries(ui_smoke PRIVATE shell32)
endif()
goldsrc_configure_target(ui_smoke)
