#!/usr/bin/env bash
set -euo pipefail

# Configuration
OPENSSL_BIN="$(brew --prefix openssl@3)/bin/openssl"
PRIVATE_KEY="private_key.pem"
PUBLIC_KEY="public_key.pem"

# Generate Ed25519 key pair using Homebrew's OpenSSL 3
"$OPENSSL_BIN" genpkey -algorithm Ed25519 -out "$PRIVATE_KEY"
"$OPENSSL_BIN" pkey -in "$PRIVATE_KEY" -pubout -out "$PUBLIC_KEY"

echo "Generated keys: $PRIVATE_KEY, $PUBLIC_KEY"
