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
# Errors of the JSON library name the place of the value, such as /parts/0/measures/2.
set(JSON_Diagnostics ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(json)

set(nlohmann_json_VERSION "v3.12.0")


set(SOURCES
  Action.cpp
  Beam.cpp
  Beaming.cpp
  Command.cpp
  ContextResolver.cpp
  Controller.cpp
  Document.cpp
  DocumentParser.cpp
  DocumentWriter.cpp
  Editor.cpp
  Event.cpp
  FontFile.cpp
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
  ParseWarning.cpp
  MusicFont.cpp
  NoteValueInput.cpp
  StructureInput.cpp
  TextFont.cpp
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
)
