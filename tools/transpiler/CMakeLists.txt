add_executable(perplexica_transpile src/main.cpp)

target_link_libraries(perplexica_transpile PRIVATE
    perplexica::core
    nlohmann_json::nlohmann_json
)

target_compile_features(perplexica_transpile PRIVATE cxx_std_23)
