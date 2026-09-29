cmake_minimum_required(VERSION 3.16)
project(keyscore LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Gui Qml Quick)

add_subdirectory(core)

qt_standard_project_setup()
qt_policy(SET QTP0001 NEW) 

qt_add_executable(keyscore
    DocumentManager.cpp
    MainCanvas.cpp
    PainterContext.cpp
    QObjectAdapter.cpp
    QtConverter.cpp
    main.cpp
)

qt_add_qml_module(keyscore
    URI Application
    VERSION 1.0
    QML_FILES
        DocumentWindow.qml
)

target_link_libraries(keyscore
    PRIVATE
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        keyscore-core
)
