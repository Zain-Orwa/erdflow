# ERDFlow — Tests
#
# Headless by design: nothing here links Qt, which is the practical proof that
# the domain and application layers are testable in isolation (ADR-002 §35).

add_executable(erdflow_tests
    main.cpp
    test_identity.cpp
    test_conceptual.cpp
    test_commands.cpp
    test_relationship_commands.cpp)

target_include_directories(erdflow_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(erdflow_tests PRIVATE
    ERDFlow::Application
    ERDFlow::Warnings)

add_test(NAME erdflow_tests COMMAND erdflow_tests)
