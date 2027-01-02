include(FetchContent)
include(GoogleTest)

FetchContent_Declare(googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG v1.18.0
    GIT_SHALLOW TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# Keyscore reads files without the schema, and the tests validate the files that it saves.
FetchContent_Declare(json_schema_validator
    GIT_REPOSITORY https://github.com/pboettch/json-schema-validator.git
    GIT_TAG 2.4.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(json_schema_validator)

add_executable(keyscore-tests
    TestMain.cpp
    TestSupport.cpp
    SvgContext.cpp
    FractionTest.cpp
    UtilTest.cpp
    TimeTableTest.cpp
    DocumentTest.cpp
    DocumentParserTest.cpp
    DocumentWriterTest.cpp
    ContextResolverTest.cpp
    BeamingTest.cpp
    LayoutPlanTest.cpp
    LineBreakerTest.cpp
    LayoutTest.cpp
    EditorTest.cpp
    NoteValueInputTest.cpp
    StructureInputTest.cpp
    PitchSpellingTest.cpp
    StringAssignmentTest.cpp
    TextFontTest.cpp
    ControllerTest.cpp
    SelectionTest.cpp
    MNXExamplesTest.cpp
    SnapshotTest.cpp
    PainterContextTest.cpp
)

target_link_libraries(keyscore-tests
    PRIVATE
        GTest::gtest
        keyscore-painter
        keyscore-core
        nlohmann_json_schema_validator::validator
)

target_compile_definitions(keyscore-tests
    PRIVATE
        KEYSCORE_MNX_EXAMPLES_DIR="${KEYSCORE_MNX_EXAMPLES_DIR}"
        KEYSCORE_MNX_SCHEMA="${KEYSCORE_MNX_SCHEMA}"
        KEYSCORE_SNAPSHOT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/snapshots"
        KEYSCORE_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

keyscore_enable_warnings(keyscore-tests)
keyscore_copy_resources(keyscore-tests)

gtest_discover_tests(keyscore-tests
    WORKING_DIRECTORY $<TARGET_FILE_DIR:keyscore-tests>
    PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    DISCOVERY_TIMEOUT 30
)

# The windows of the app, with its QML, on the offscreen platform.
if(KEYSCORE_BUILD_APP)
    find_package(Qt6 REQUIRED COMPONENTS Test)

    add_executable(keyscore-app-tests
        AppTestMain.cpp
        AppTest.cpp
    )

    target_link_libraries(keyscore-app-tests
        PRIVATE
            GTest::gtest
            Qt6::Test
            keyscore-appplugin
    )

    target_compile_definitions(keyscore-app-tests
        PRIVATE
            KEYSCORE_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
    )

    keyscore_enable_warnings(keyscore-app-tests)
    keyscore_copy_resources(keyscore-app-tests)

    gtest_discover_tests(keyscore-app-tests
        WORKING_DIRECTORY $<TARGET_FILE_DIR:keyscore-app-tests>
        PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
        DISCOVERY_TIMEOUT 30
    )
endif()
