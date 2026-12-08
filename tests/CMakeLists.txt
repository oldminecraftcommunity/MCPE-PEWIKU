add_executable(pewiku_tests
    main.cpp
    RandomTest.cpp
)
target_link_libraries(pewiku_tests PRIVATE pewiku_common doctest)
pewiku_set_warnings(pewiku_tests)
if(WIN32)
    target_compile_definitions(pewiku_tests PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

add_test(NAME pewiku_tests COMMAND pewiku_tests)
