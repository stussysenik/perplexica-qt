FetchContent_Declare(
    Catch2
    GIT_REPOSITORY https://github.com/catchorg/Catch2.git
    GIT_TAG        v3.6.0
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(Catch2)

add_executable(perplexica_tests
    test_core.cpp
    test_models.cpp
    test_db.cpp
    test_agents.cpp
)

target_link_libraries(perplexica_tests PRIVATE
    perplexica::lib
    perplexica::core
    Catch2::Catch2WithMain
)

include(Catch)
catch_discover_tests(perplexica_tests)
