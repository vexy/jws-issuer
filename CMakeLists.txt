# Basics
cmake_minimum_required(VERSION 3.20)
project(jws_mac_demo LANGUAGES CXX)

# C++20 setup
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Locate Homebrew packages on Apple Silicon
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

# Exclude unused features from jwt-cpp
set(JWT_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JWT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(JWT_BUILD_DOCS OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(jwt-cpp)

# Exec and includes
add_executable(${PROJECT_NAME}
    src/main.cpp
    include/EnvReader.hpp
    include/JWSService.hpp
)

target_include_directories(${PROJECT_NAME} PRIVATE include)

# Testing
enable_testing()

set(JWS_TEST_TARGETS
    test_token_lifecycle
    test_tampering
    test_claims_expiry
    test_key_rotation
)

foreach(test_name IN LISTS JWS_TEST_TARGETS)
    add_executable(${test_name}
        tests/${test_name}.cpp
        tests/test_helpers.hpp
        include/EnvReader.hpp
        include/JWSService.hpp
    )

    target_include_directories(${test_name} PRIVATE include tests)

    target_link_libraries(${test_name} PRIVATE
        jwt-cpp::jwt-cpp
        OpenSSL::SSL
        OpenSSL::Crypto
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${test_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    add_test(
        NAME ${test_name}
        COMMAND ${test_name}
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    )
endforeach()


# Linking
target_link_libraries(${PROJECT_NAME} PRIVATE
    jwt-cpp::jwt-cpp
    OpenSSL::SSL
    OpenSSL::Crypto
)

# Add compiler warnings
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(${PROJECT_NAME} PRIVATE -Wall -Wextra -Wpedantic)
endif()
