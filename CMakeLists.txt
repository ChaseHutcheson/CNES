cmake_minimum_required(VERSION 3.20)
project(6502_Emulator LANGUAGES CXX)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(6502_Emulator
        src/bus.cpp
        src/cpu.cpp
        main.cpp
)
target_include_directories(6502_Emulator PRIVATE include)
target_compile_features(6502_Emulator PRIVATE cxx_std_20)

include(FetchContent)

# JSON LIB
FetchContent_Declare(json URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz)
FetchContent_MakeAvailable(json)

target_link_libraries(6502_Emulator PRIVATE nlohmann_json::nlohmann_json)