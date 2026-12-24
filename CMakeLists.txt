cmake_minimum_required(VERSION 3.20)
project(arvion_core VERSION 0.5.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(arvion_core
    src/net/message.cpp
    src/net/peer_manager.cpp
    src/mempool/mempool.cpp
)
target_include_directories(arvion_core PUBLIC include)
target_compile_features(arvion_core PUBLIC cxx_std_20)

if(MSVC)
    target_compile_options(arvion_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(arvion_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_executable(arvion_tests tests/test_v05.cpp)
target_link_libraries(arvion_tests PRIVATE arvion_core)
add_test(NAME arvion_tests COMMAND arvion_tests)
