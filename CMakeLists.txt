# Basics
cmake_minimum_required(VERSION 3.20)
project(jws_mac_demo LANGUAGES CXX)

# C++20 setup
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Help CMake locate Homebrew packages on Apple Silicon
list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew" "/usr/local")

if(EXISTS "/opt/homebrew/opt/openssl@3")
    set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
elseif(EXISTS "/usr/local/opt/openssl@3")
    set(OPENSSL_ROOT_DIR "/usr/local/opt/openssl@3")
endif()

find_package(OpenSSL REQUIRED)

# Fetch Thalhammer/jwt-cpp
include(FetchContent)
FetchContent_Declare(
    jwt-cpp
    GIT_REPOSITORY https://github.com/Thalhammer/jwt-cpp
    GIT_TAG        v0.7.3
)

# Exclude some options from jwt-cpp
set(JWT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JWT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JWT_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(jwt-cpp)

# Executable definition
add_executable(jws_demo main.cpp)

# Linker
target_link_libraries(jws_demo PRIVATE
    jwt-cpp::jwt-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
)

# Enable useful compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(jws_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()

