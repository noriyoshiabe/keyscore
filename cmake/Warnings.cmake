option(KEYSCORE_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

# Enabled per target, so that the third-party code fetched by CMake keeps its own settings.
# Unused parameters are left out: empty overrides of virtual functions have many of them.
function(keyscore_enable_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /W4 /wd4100)
        if(KEYSCORE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wno-unused-parameter)
        if(KEYSCORE_WARNINGS_AS_ERRORS)
            target_compile_options(${target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
