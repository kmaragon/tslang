find_package(Catch2 CONFIG REQUIRED)

set(TESTS
        class_tests.cpp
        declare_tests.cpp
        export_tests.cpp
        expression_tests.cpp
        import_tests.cpp
        interface_tests.cpp
        namespace_tests.cpp
        parser_tests.cpp
        jsx_tests.cpp
        statement_tests.cpp
        type_tests.cpp
        transition_listener.cpp
        transition_logger.cpp
)

add_executable(tscparse.test ${TESTS})
target_link_libraries(
        tscparse.test
        tscparse
        tsclex
        tsccore
        tscfakes
        Catch2::Catch2WithMain)

add_test(tscparse_test tscparse.test)