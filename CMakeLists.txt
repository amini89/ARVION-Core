cmake_minimum_required(VERSION 3.22)
project(arvion_core VERSION 0.23.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(Threads REQUIRED)

include(FetchContent)
set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SECP256K1_INSTALL OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_BENCHMARK OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_EXHAUSTIVE_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_CTIME_TESTS OFF CACHE BOOL "" FORCE)
set(SECP256K1_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_ECDH OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_RECOVERY OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_EXTRAKEYS OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_SCHNORRSIG OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_MUSIG OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_ELLSWIFT OFF CACHE BOOL "" FORCE)
set(SECP256K1_ENABLE_MODULE_SILENTPAYMENTS OFF CACHE BOOL "" FORCE)
FetchContent_Declare(secp256k1
    URL https://github.com/bitcoin-core/secp256k1/releases/download/v0.8.0/libsecp256k1-0.8.0.tar.gz
    URL_HASH SHA256=dd685546f9e717b9adde329acd5a4cd8083d40f710fdb0a603ee5a83f908132b
)
FetchContent_MakeAvailable(secp256k1)

add_library(arvion_core
    src/consensus/monetary.cpp
    src/chain/block_header.cpp
    src/chain/block.cpp
    src/chain/transaction.cpp
    src/chain/merkle.cpp
    src/chain/utxo.cpp
    src/chain/authorization.cpp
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
target_link_libraries(arvion_core PUBLIC Threads::Threads secp256k1)
target_compile_definitions(arvion_core PUBLIC SECP256K1_STATIC)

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
foreach(test_name IN ITEMS test_v05 test_v06 test_v07 test_v08 test_v09 test_v10 test_v11 test_v12 test_v13 test_v14 test_v15 test_v16 test_v17 test_v18 test_v19 test_v20 test_v21 test_v22 test_v23)
    add_executable(arvion_${test_name} tests/${test_name}.cpp)
    target_link_libraries(arvion_${test_name} PRIVATE arvion_core)
    if(MSVC)
        target_compile_options(arvion_${test_name} PRIVATE /UNDEBUG)
    else()
        target_compile_options(arvion_${test_name} PRIVATE -UNDEBUG)
    endif()
    add_test(NAME ${test_name} COMMAND arvion_${test_name})
endforeach()
