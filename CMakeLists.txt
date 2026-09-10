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

FetchContent_Declare(
    json_schema_validator
    URL https://github.com/pboettch/json-schema-validator/archive/refs/tags/2.4.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(json_schema_validator)

qt_standard_project_setup()
qt_policy(SET QTP0001 NEW) 

qt_add_executable(keyscore
    main.cpp
    ApplicationModel.cpp
    Document.cpp
    DocumentParser.cpp
    DocumentDescriber.cpp
    MNX.cpp
    MusicFont.cpp
    Observer.cpp
    ScrollLayoutStrategy.cpp
    Blackboard.cpp
    BlackboardDescriber.cpp
    Representation.cpp
    Renderer.cpp
    MainCanvas.cpp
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
        nlohmann_json_schema_validator::validator
)
