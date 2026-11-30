#!/usr/bin/env bash
set -euo pipefail

# Configuration
OPENSSL_BIN="$(brew --prefix openssl@3)/bin/openssl"
KEYS_DIR="keys"
ENV_FILE=".env"
KID="${1:-ed25519-$(date -u +%Y%m%d-%H%M%S)}"

mkdir -p "$KEYS_DIR"

PRIVATE_KEY="$KEYS_DIR/${KID}.priv.pem"
PUBLIC_KEY="$KEYS_DIR/${KID}.pub.pem"

# 1. Generate Ed25519 key pair (restrict private key permissions)
umask 077
"$OPENSSL_BIN" genpkey -algorithm Ed25519 -out "$PRIVATE_KEY"
umask 022
"$OPENSSL_BIN" pkey -in "$PRIVATE_KEY" -pubout -out "$PUBLIC_KEY"

# 2. Update root symlinks so fallback paths (private_key.pem / public_key.pem) always work
ln -sf "$PRIVATE_KEY" "private_key.pem"
ln -sf "$PUBLIC_KEY" "public_key.pem"

# 3. Helper to safely update or append a key=value entry in .env (macOS/BSD compatible)
upsert_env() {
    local key="$1"
    local val="$2"
    if [ ! -f "$ENV_FILE" ]; then
        printf "%s=%s\n" "$key" "$val" > "$ENV_FILE"
        return
    fi

    if grep -q "^${key}=" "$ENV_FILE"; then
        awk -v k="$key" -v v="$val" '
            BEGIN { FS=OFS="=" }
            $1 == k { $0 = k "=" v }
            { print }
        ' "$ENV_FILE" > "${ENV_FILE}.tmp" && mv "${ENV_FILE}.tmp" "$ENV_FILE"
    else
        printf "\n%s=%s\n" "$key" "$val" >> "$ENV_FILE"
    fi
}

# Preserve previous active key in .env if its public key file still exists; otherwise clean stale entries
if [ -f "$ENV_FILE" ]; then
    OLD_KID=$(grep -E '^JWS_KEY_ID=' "$ENV_FILE" | cut -d'=' -f2- || true)
    OLD_PUB=$(grep -E '^PUBLIC_KEY_PATH=' "$ENV_FILE" | cut -d'=' -f2- || true)

    if [ -n "$OLD_KID" ] && [ -n "$OLD_PUB" ] && [ "$OLD_KID" != "$KID" ] && [ -f "$OLD_PUB" ]; then
        upsert_env "PREVIOUS_KEY_ID" "$OLD_KID"
        upsert_env "PREVIOUS_PUBLIC_KEY_PATH" "$OLD_PUB"
    else
        grep -vE '^(PREVIOUS_KEY_ID|PREVIOUS_PUBLIC_KEY_PATH)=' "$ENV_FILE" > "${ENV_FILE}.tmp" || true
        mv "${ENV_FILE}.tmp" "$ENV_FILE"
    fi
fi


# Point .env to the newly generated active key pair
upsert_env "PRIVATE_KEY_PATH" "$PRIVATE_KEY"
upsert_env "PUBLIC_KEY_PATH" "$PUBLIC_KEY"
upsert_env "JWS_KEY_ID" "$KID"

echo "Generated new key pair and updated $ENV_FILE:"
echo "  JWS_KEY_ID=$KID"
echo "  PRIVATE_KEY_PATH=$PRIVATE_KEY (symlinked at private_key.pem)"
echo "  PUBLIC_KEY_PATH=$PUBLIC_KEY (symlinked at public_key.pem)"
