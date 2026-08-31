# ERDFlow — Domain layer (ADR-002 §11)
#
# The innermost, most stable layer. It links nothing but the standard library:
# no Qt, no filesystem, no database driver, no AI provider.

add_library(erdflow_domain STATIC
    src/identity/Uuid.cpp
    src/identity/IdGenerator.cpp
    src/conceptual/Entity.cpp
    src/conceptual/Relationship.cpp
    src/conceptual/ConceptualModel.cpp)

add_library(ERDFlow::Domain ALIAS erdflow_domain)

target_include_directories(erdflow_domain PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>)

target_link_libraries(erdflow_domain PRIVATE ERDFlow::Warnings)

set_target_properties(erdflow_domain PROPERTIES
    POSITION_INDEPENDENT_CODE ON)
