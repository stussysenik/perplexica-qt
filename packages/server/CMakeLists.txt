file(GLOB SERVER_SOURCES
    src/main.cpp
    src/controllers/*.cpp
)

add_executable(perplexica_server ${SERVER_SOURCES})

target_include_directories(perplexica_server PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)

target_link_libraries(perplexica_server PRIVATE
    perplexica::lib
    httplib::httplib
    Threads::Threads
)

target_compile_features(perplexica_server PRIVATE cxx_std_23)
