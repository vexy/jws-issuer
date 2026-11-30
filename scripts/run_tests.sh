#!/bin/bash

set -e

BUILD_DIR="build"

echo "Configuring CMake project..."
cmake -S . -B "$BUILD_DIR"

echo "Building test targets..."
cmake --build "$BUILD_DIR" --target test_token_lifecycle test_tampering test_claims_expiry test_key_rotation -j

echo "Running tests..."
ctest --test-dir "$BUILD_DIR" --output-on-failure --verbose
