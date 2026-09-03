cmake_minimum_required(VERSION 3.25)
project(perplexica
    VERSION 1.0.0
    LANGUAGES CXX
    DESCRIPTION "Vane — privacy-focused AI answering engine, C++/Qt+QML"
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --- Options ---
option(PERPLEXICA_BUILD_SERVER  "Build the HTTP server"   ON)
option(PERPLEXICA_BUILD_FRONTEND "Build the Qt/QML desktop UI" ON)
option(PERPLEXICA_BUILD_TOOLS    "Build the transpiler tool" ON)
option(PERPLEXICA_BUILD_TESTS     "Build tests"             ON)

# --- Dependencies (system) ---
find_package(CURL REQUIRED)
find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)
find_package(SQLite3 REQUIRED)
# CMake 3.35+ deprecates SQLite::SQLite3 → SQLite3::SQLite3. Provide alias.
if(NOT TARGET SQLite3::SQLite3 AND TARGET SQLite::SQLite3)
    add_library(SQLite3::SQLite3 ALIAS SQLite::SQLite3)
endif()

# --- Dependencies (FetchContent: header-only / lightweight) ---
include(FetchContent)

FetchContent_Declare(
    json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG        v3.11.3
    GIT_SHALLOW    TRUE
)
FetchContent_Declare(
    httplib
    GIT_REPOSITORY https://github.com/yhirose/cpp-httplib.git
    GIT_TAG        v0.18.6
    GIT_SHALLOW    TRUE
)

FetchContent_MakeAvailable(json httplib)

# --- Packages ---
add_subdirectory(packages/core)
add_subdirectory(packages/libperplexica)

if(PERPLEXICA_BUILD_SERVER)
    add_subdirectory(packages/server)
endif()
if(PERPLEXICA_BUILD_FRONTEND)
    add_subdirectory(packages/frontend)
endif()
if(PERPLEXICA_BUILD_TOOLS)
    add_subdirectory(tools/transpiler)
endif()
if(PERPLEXICA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
