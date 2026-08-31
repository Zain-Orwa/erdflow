# ERDFlow — root build
#
# ROADMAP Phase 1. The smallest professional structure that configures and
# builds on macOS, Linux and Windows.
#
# Targets mirror ADR-002's layers so the dependency direction is enforced by
# the build, not only by convention:
#
#   erdflow_desktop  →  erdflow_application  →  erdflow_domain
#
# erdflow_domain and erdflow_application link no Qt. If either ever needs to,
# the boundary has leaked (ADR-002 §34).

cmake_minimum_required(VERSION 3.21)

project(ERDFlow
    VERSION 0.1.0
    DESCRIPTION "Visual database design: draw once, progressively refine"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)

# Helps clangd and clang-tidy in editors.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ERDFLOW_BUILD_DESKTOP "Build the Qt 6 desktop application" ON)
option(ERDFLOW_BUILD_TESTS   "Build the test target"              ON)
option(ERDFLOW_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(cmake/ERDFlowWarnings.cmake)

add_subdirectory(domain)
add_subdirectory(application)

if(ERDFLOW_BUILD_DESKTOP)
    # QUIET so a core-only checkout still configures on a machine without Qt.
    find_package(Qt6 6.5 COMPONENTS Widgets QUIET)
    if(Qt6_FOUND)
        add_subdirectory(app/desktop)
    else()
        message(WARNING
            "Qt 6 Widgets not found — skipping erdflow_desktop. "
            "The domain, application and test targets still build. "
            "Set CMAKE_PREFIX_PATH to your Qt installation to build the app.")
    endif()
endif()

if(ERDFLOW_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

message(STATUS "ERDFlow ${PROJECT_VERSION} — build type: ${CMAKE_BUILD_TYPE}")
