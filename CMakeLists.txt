cmake_minimum_required(VERSION 3.16)
project(keyscore LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Gui Qml Quick)
find_package(Freetype REQUIRED)

include(FetchContent)

FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

qt_standard_project_setup()
qt_policy(SET QTP0001 NEW) 

qt_add_executable(keyscore
    main.cpp
    MainCanvas.cpp
    FontManager.cpp
    ScoreRenderer.cpp
    MNX.cpp
    Document.cpp
    DocumentReader.cpp
)

qt_add_qml_module(keyscore
    URI Application
    VERSION 1.0
    QML_FILES
        main.qml
)

target_link_libraries(keyscore
    PRIVATE
        Qt6::Gui
        Qt6::Qml
        Qt6::Quick
        Freetype::Freetype
        nlohmann_json::nlohmann_json
)
