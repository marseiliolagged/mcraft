cmake_minimum_required(VERSION 3.22)
project(mcraft LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# --- Fetch SFML 3 ---
FetchContent_Declare(
    SFML
    GIT_REPOSITORY https://github.com/SFML/SFML.git
    GIT_TAG 3.0.2
)

FetchContent_MakeAvailable(SFML)

# --- Executable ---
add_executable(mcraft
    src/main.cpp
    src/Game/Game.cpp
)

target_include_directories(mcraft
    PRIVATE src
)

target_link_libraries(mcraft
    PRIVATE
        SFML::Graphics
        SFML::Window
        SFML::System
)
