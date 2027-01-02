# Runtime resources that are not stored in this repository.
#
# - Bravura (SMuFL reference font, SIL Open Font License 1.1)
# - Edwin (text font of MuseScore, SIL Open Font License 1.1)
# - MNX JSON schema and example documents (W3C Music Notation Community Group)
#
# They are pinned to a commit so that layout and snapshot tests stay
# reproducible. The fonts are copied next to the executable under "resources/".
# The tests read the schema and the examples where CMake fetched them.

include(FetchContent)

FetchContent_Declare(bravura
    GIT_REPOSITORY https://github.com/steinbergmedia/bravura.git
    GIT_TAG 37b194378b710cc40e406ab6c4b07608bb9548ae # bravura-1.482
    GIT_SHALLOW FALSE
)

FetchContent_Declare(edwin
    GIT_REPOSITORY https://github.com/MuseScoreFonts/Edwin.git
    GIT_TAG 14d82aca352c18d7cd31a40e7fa0d2e40b3f2805 # 0.54
    GIT_SHALLOW FALSE
)

FetchContent_Declare(mnx
    GIT_REPOSITORY https://github.com/w3c-cg/mnx.git
    GIT_TAG f2f764985aabf663f5f384b47a34b791c41ad972
    GIT_SHALLOW FALSE
)

FetchContent_MakeAvailable(bravura edwin mnx)

set(KEYSCORE_RESOURCE_FILES
    ${bravura_SOURCE_DIR}/redist/otf/Bravura.otf
    ${bravura_SOURCE_DIR}/redist/Bravura.json
    ${bravura_SOURCE_DIR}/redist/OFL.txt
    ${edwin_SOURCE_DIR}/Edwin-Roman.otf
)

set(KEYSCORE_MNX_SCHEMA ${mnx_SOURCE_DIR}/docs/mnx-schema.json)

set(KEYSCORE_MNX_EXAMPLES_DIR ${mnx_SOURCE_DIR}/doctools/media/examples/json)

# The copy runs on every build, not after a link, so that a new Bravura or MNX commit reaches the copies without a link.
# copy_if_different leaves the files that have not changed as they are.
function(keyscore_copy_resources target)
    add_custom_target(${target}-resources ALL
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${target}>/resources
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${KEYSCORE_RESOURCE_FILES} $<TARGET_FILE_DIR:${target}>/resources
        COMMAND ${CMAKE_COMMAND} -E copy_if_different ${edwin_SOURCE_DIR}/LICENSE.txt $<TARGET_FILE_DIR:${target}>/resources/Edwin-LICENSE.txt
        VERBATIM
    )
    add_dependencies(${target} ${target}-resources)
endfunction()
