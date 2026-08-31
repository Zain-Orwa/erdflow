# ERDFlow — Application layer (ADR-002 §8)
#
# Orchestrates use cases and owns the command/undo history. Depends on the
# Domain and on nothing above it.

add_library(erdflow_application STATIC
    src/CommandStack.cpp
    src/commands/EntityCommands.cpp
    src/commands/RelationshipCommands.cpp)

add_library(ERDFlow::Application ALIAS erdflow_application)

target_include_directories(erdflow_application PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

target_link_libraries(erdflow_application
    PUBLIC  ERDFlow::Domain
    PRIVATE ERDFlow::Warnings)

set_target_properties(erdflow_application PROPERTIES
    POSITION_INDEPENDENT_CODE ON)
