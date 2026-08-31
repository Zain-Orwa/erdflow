# Shared warning configuration.
#
# Link this interface target into every ERDFlow target so the whole codebase
# is held to the same standard. -Wconversion is deliberately included: silent
# narrowing around 128-bit ids and byte packing is exactly the class of bug
# that is expensive to find later.

add_library(erdflow_warnings INTERFACE)
add_library(ERDFlow::Warnings ALIAS erdflow_warnings)

if(MSVC)
    target_compile_options(erdflow_warnings INTERFACE
        /W4
        /permissive-
        /utf-8
        /Zc:__cplusplus)
    if(ERDFLOW_WARNINGS_AS_ERRORS)
        target_compile_options(erdflow_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(erdflow_warnings INTERFACE
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Wsign-conversion
        -Wnon-virtual-dtor
        -Woverloaded-virtual
        -Wcast-qual
        -Wdouble-promotion)
    if(ERDFLOW_WARNINGS_AS_ERRORS)
        target_compile_options(erdflow_warnings INTERFACE -Werror)
    endif()
endif()
