cmake_minimum_required(VERSION 3.16)
project(keyscore-core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Freetype REQUIRED)

include(FetchContent)

FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json)

set(nlohmann_json_VERSION "v3.12.0")

FetchContent_Declare(json_schema_validator
    URL https://github.com/pboettch/json-schema-validator/archive/refs/tags/2.4.0.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(json_schema_validator)

set(SOURCES
  Document.cpp
  DocumentParser.cpp
  MNX.cpp
  MusicFont.cpp
  Util.cpp
  Controller.cpp
  Window.cpp
  View.cpp
  Layout.cpp
  LayoutContext.cpp
  LayoutResolver.cpp
  LayoutPlan.cpp
  LayoutInflater.cpp
  LayoutAligner.cpp
  LayoutDimensioner.cpp
  ViewInflater.cpp
  Event.cpp
  Action.cpp
  Responder.cpp
  State.cpp
  Command.cpp
  Editor.cpp
)

add_library(keyscore-core ${SOURCES})

target_link_libraries(keyscore-core
    PUBLIC
        Freetype::Freetype
        nlohmann_json::nlohmann_json
        nlohmann_json_schema_validator::validator
)
