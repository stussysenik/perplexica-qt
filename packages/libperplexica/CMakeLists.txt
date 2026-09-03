file(GLOB_RECURSE LIB_SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_library(perplexica_lib ${LIB_SOURCES})
add_library(perplexica::lib ALIAS perplexica_lib)

target_include_directories(perplexica_lib PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
)

target_link_libraries(perplexica_lib PUBLIC
    perplexica::core
    CURL::libcurl
    OpenSSL::SSL
    SQLite::SQLite3
    nlohmann_json::nlohmann_json
    Threads::Threads
)

target_compile_features(perplexica_lib PUBLIC cxx_std_23)

# Keep binary lean — no RTTI, no exceptions across the boundary where avoidably
target_compile_options(perplexica_lib PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)
