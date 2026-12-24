cmake_minimum_required(VERSION 3.20)
project(arvion_core VERSION 0.15.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

add_library(arvion_core
    src/consensus/monetary.cpp
    src/chain/block_header.cpp
    src/chain/transaction.cpp
    src/chain/merkle.cpp
    src/chain/utxo.cpp
    src/net/message.cpp
    src/net/peer_manager.cpp
    src/net/peer_sessions.cpp
    src/net/peer_network.cpp
    src/net/peer_heartbeat.cpp
    src/net/tcp.cpp
    src/net/handshake.cpp
    src/mempool/mempool.cpp
)
target_include_directories(arvion_core PUBLIC include)
target_compile_features(arvion_core PUBLIC cxx_std_20)
target_link_libraries(arvion_core PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(arvion_core PUBLIC ws2_32 bcrypt)
else()
    find_package(OpenSSL REQUIRED COMPONENTS Crypto)
    target_link_libraries(arvion_core PUBLIC OpenSSL::Crypto)
endif()

if(MSVC)
    target_compile_options(arvion_core PRIVATE /W4 /permissive-)
else()
    target_compile_options(arvion_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

enable_testing()
foreach(test_name IN ITEMS test_v05 test_v06 test_v07 test_v08 test_v09 test_v10 test_v11 test_v12 test_v13 test_v14 test_v15)
    add_executable(arvion_${test_name} tests/${test_name}.cpp)
    target_link_libraries(arvion_${test_name} PRIVATE arvion_core)
    if(MSVC)
        target_compile_options(arvion_${test_name} PRIVATE /UNDEBUG)
    else()
        target_compile_options(arvion_${test_name} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ${test_name} COMMAND arvion_${test_name})
endforeach()
