cmake_minimum_required(VERSION 3.21)
project(keyscore LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

option(KEYSCORE_BUILD_APP "Build the Qt Quick application (requires Qt 6.7 or later)" ON)
option(KEYSCORE_BUILD_TESTS "Build the tests" ON)

include(cmake/Resources.cmake)
include(cmake/Warnings.cmake)

find_package(Qt6 REQUIRED COMPONENTS Gui)

add_subdirectory(core)

# QPainter backend of DrawContext. Kept separate from the app so that the
# snapshot tests can render without Qt Quick.
add_library(keyscore-painter STATIC
    PainterContext.cpp
)
target_include_directories(keyscore-painter PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
keyscore_enable_warnings(keyscore-painter)
target_link_libraries(keyscore-painter
    PUBLIC
        Qt6::Gui
        keyscore-core
)

if(KEYSCORE_BUILD_APP)
    find_package(Qt6 6.7 REQUIRED COMPONENTS Qml Quick)

    qt_standard_project_setup()
    qt_policy(SET QTP0001 NEW)

    # The app is a library, so that the tests can open its windows.
    qt_add_library(keyscore-app STATIC
        DocumentManager.cpp
        KeyScript.cpp
        MainCanvas.cpp
        QObjectAdapter.cpp
        QtConverter.cpp
    )

    # Compiled by qmlcachegen (Qt 6.11), the enums of MessageDialog, such as MessageDialog.Save, read as undefined.
    # The QML engine reads them from the source.
    set_source_files_properties(DocumentWindow.qml PROPERTIES QT_QML_SKIP_CACHEGEN TRUE)

    qt_add_qml_module(keyscore-app
        URI Application
        VERSION 1.0
        OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/Application
        QML_FILES
            DocumentWindow.qml
            MessageWindow.qml
    )

    target_link_libraries(keyscore-app
        PUBLIC
            Qt6::Gui
            Qt6::Qml
            Qt6::Quick
            keyscore-core
            keyscore-painter
    )

    # The plugin of a static QML module links the module privately.
    # Its users link only the plugin, so that the libraries come once on the link line.
    target_link_libraries(keyscore-appplugin PUBLIC keyscore-app)

    keyscore_enable_warnings(keyscore-app)

    qt_add_executable(keyscore
        main.cpp
    )

    target_link_libraries(keyscore
        PRIVATE
            keyscore-appplugin
    )

    keyscore_enable_warnings(keyscore)
    keyscore_copy_resources(keyscore)
endif()

if(KEYSCORE_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
