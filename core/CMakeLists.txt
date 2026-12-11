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
    GIT_REPOSITORY https://github.com/pboettch/json-schema-validator.git
    GIT_TAG 2.4.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(json_schema_validator)

set(SOURCES
  Action.cpp
  Command.cpp
  ContextResolver.cpp
  Controller.cpp
  Document.cpp
  DocumentParser.cpp
  DocumentWriter.cpp
  Editor.cpp
  Event.cpp
  Layout.cpp
  LayoutAligner.cpp
  LayoutContext.cpp
  LayoutDimensioner.cpp
  LayoutInflater.cpp
  LayoutPlan.cpp
  LayoutSlurConnector.cpp
  LayoutTieConnector.cpp
  LayoutTupletConnector.cpp
  LineBreaker.cpp
  MNX.cpp
  MusicFont.cpp
  NoteValueInput.cpp
  StructureInput.cpp
  PitchSpelling.cpp
  Responder.cpp
  RhythmSpelling.cpp
  State.cpp
  StringAssignment.cpp
  Util.cpp
  View.cpp
  ViewInflater.cpp
  Window.cpp
)

add_library(keyscore-core ${SOURCES})
keyscore_enable_warnings(keyscore-core)

target_link_libraries(keyscore-core
    PUBLIC
        Freetype::Freetype
        nlohmann_json::nlohmann_json
        nlohmann_json_schema_validator::validator
)
