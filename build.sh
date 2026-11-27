#!/usr/bin/env bash
set -euo pipefail

# Ensure Homebrew OpenSSL is available
if ! command -v brew &> /dev/null; then
    echo "Error: Homebrew is not installed."
    exit 1
fi

OPENSSL_DIR=$(brew --prefix openssl@3)

# Verify OpenSSL is actually installed
if [ ! -d "$OPENSSL_DIR" ]; then
    echo "OpenSSL 3 not found. Installing via Homebrew..."
    brew install openssl@3
fi

# Remove stale cache if a previous configure failed
if [ -f "build/CMakeCache.txt" ] && ! grep -q "OPENSSL_CRYPTO_LIBRARY:FILEPATH=/" "build/CMakeCache.txt"; then
    rm -rf build
fi


# Configure CMake with explicit OpenSSL paths
cmake -B build \
    -DOPENSSL_ROOT_DIR="$OPENSSL_DIR" \
    -DOPENSSL_INCLUDE_DIR="$OPENSSL_DIR/include" \
    -DOPENSSL_CRYPTO_LIBRARY="$OPENSSL_DIR/lib/libcrypto.dylib" \
    -DOPENSSL_SSL_LIBRARY="$OPENSSL_DIR/lib/libssl.dylib" \
    -DCMAKE_BUILD_TYPE=Release

# Make the magic happens !!
cmake --build build -j"$(sysctl -n hw.ncpu)"
