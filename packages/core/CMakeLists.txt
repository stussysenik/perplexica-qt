# log.cpp isolates <chrono>/<format>; types.cpp holds the JSON serializers;
# prompts.cpp loads prompt templates from disk at runtime.
add_library(perplexica_core src/log.cpp src/types.cpp src/prompts.cpp)
add_library(perplexica::core ALIAS perplexica_core)

target_include_directories(perplexica_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)

target_link_libraries(perplexica_core PUBLIC nlohmann_json::nlohmann_json)
target_compile_features(perplexica_core PUBLIC cxx_std_23)
