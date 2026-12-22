# Compiler warnings for Hopper's own code. Warnings as errors is opt-in so that a
# newer compiler or Qt release cannot break a release build by itself.

option(HOPPER_WARNINGS_AS_ERRORS "Fail the build on compiler warnings" OFF)

function(hopper_enable_warnings arg_target)
    if(MSVC)
        target_compile_options(${arg_target} PRIVATE /W3)
        if(HOPPER_WARNINGS_AS_ERRORS)
            target_compile_options(${arg_target} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${arg_target} PRIVATE -Wall -Wextra)
        if(HOPPER_WARNINGS_AS_ERRORS)
            target_compile_options(${arg_target} PRIVATE -Werror)
        endif()
    endif()
endfunction()
