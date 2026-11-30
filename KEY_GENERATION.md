# Key Generation & Rotation

This project signs and verifies JWS tokens using **EdDSA (`Ed25519`)** keys generated via OpenSSL 3. It supports zero-downtime key generation and old keys invalidation.

> [!NOTE]
> Make sure to use **Homebrew OpenSSL 3** (`$(brew --prefix openssl@3)/bin/openssl`). On macOS, the default `/usr/bin/openssl` binary is LibreSSL, which may fail or lack full support for `Ed25519` key generation commands.

---

## Generate initial keys using provided scripts (Recommended)

Use [`scripts/gen_keys.sh`](scripts/gen_keys.sh) to generate a versioned Ed25519 key pair inside `keys/`, create root symlinks (`private_key.pem` and `public_key.pem`), and automatically update your `.env` file:

```bash
chmod +x scripts/gen_keys.sh
./scripts/gen_keys.sh
```

You can also pass a custom key identifier (`kid`) if desired:

```bash
./scripts/gen_keys.sh ed25519-key-1
```

### Manual Generation (Alternative)

If you prefer generating keys manually with Homebrew OpenSSL 3:

```bash
mkdir -p keys
$(brew --prefix openssl@3)/bin/openssl genpkey -algorithm Ed25519 -out keys/private_key.pem
$(brew --prefix openssl@3)/bin/openssl pkey -in keys/private_key.pem -pubout -out keys/public_key.pem
```

> [!IMPORTANT]
> After generating keys manually, update `.env` so [`JWSService`](include/JWSService.hpp) and `src/main.cpp` load the active key paths and `JWS_KEY_ID`.

Example `.env`:
```env
# Cryptographic keys (Ed25519 PEM files)
PRIVATE_KEY_PATH=keys/ed25519-20261130-153128.priv.pem
PUBLIC_KEY_PATH=keys/ed25519-20261130-153128.pub.pem

# JWS Header & Standard Claims
JWS_ISSUER=jws-mac-demo
JWS_AUDIENCE=jws-client-api
JWS_KEY_ID=ed25519-20261130-153128

# Default Subject & Custom Role Claim
JWS_SUBJECT=demo-user
JWS_ROLE=admin
```

---

## Zero-Downtime Key Rotation

Key rotation replaces your active signing key with a new one **without invalidating active user tokens** issued shortly before the switch.

### How [`JWSService`](include/JWSService.hpp) Handles Rotation
1. **Issuing (`issue()`):** Always signs new tokens with the active private key (`PRIVATE_KEY_PATH`) and writes the active `JWS_KEY_ID` into the token's `kid` header.
2. **Verifying (`verify()`):** Inspects the incoming token's `kid` header and looks up the matching public key across both:
   * Active key (`JWS_KEY_ID` → `PUBLIC_KEY_PATH`)
   * Previous key (`PREVIOUS_KEY_ID` → `PREVIOUS_PUBLIC_KEY_PATH`)
3. **Rejecting unknown/retired keys:** Tokens signed with missing, unrecognized, or retired `kid` values are immediately rejected with `jwt::error::signature_verification_exception`.

### Rotation Lifecycle (3 Steps)

1. **Rotate to a new active key:**
   Run [`scripts/gen_keys.sh`](scripts/gen_keys.sh). Before switching `JWS_KEY_ID` to the newly generated key, the script automatically moves your outgoing key into `PREVIOUS_KEY_ID` and `PREVIOUS_PUBLIC_KEY_PATH` inside `.env`.
   ```bash
   ./scripts/gen_keys.sh
   ```
2. **Wait out the overlap window:**
   Keep the previous public key in `.env` until all tokens signed by the old key have expired. With the default **10-minute token TTL** and **10-second clock leeway**, wait at least **15 minutes** before retiring the old key.
3. **Retire and delete old keys:**
   Run [`scripts/key_cleanup.sh`](scripts/key_cleanup.sh) to remove expired `.pem` files from `keys/` and clear `PREVIOUS_*` entries from `.env`.

---

## Cleaning Up Retired Keys

Use [`scripts/key_cleanup.sh`](scripts/key_cleanup.sh) to safely delete non-active `.pem` files once their retention window has passed:

```bash
# Preview which keys and .env entries would be removed (safe, makes no changes)
./scripts/key_cleanup.sh --dry-run

# Remove non-active keys older than the default 15-minute retention window
./scripts/key_cleanup.sh

# Force immediate cleanup of all non-active keys (0-minute retention)
./scripts/key_cleanup.sh --retention 0
```

---

## Which Script to Use When

| Scenario | Script to Run | What It Does |
| :--- | :--- | :--- |
| **First-time project setup** | `./scripts/gen_keys.sh` | Generates initial Ed25519 key pair in `keys/`, creates root symlinks, and populates `.env`. |
| **Routine or emergency key rotation** | `./scripts/gen_keys.sh` | Generates a new key pair, promotes the outgoing key to `PREVIOUS_*` in `.env`, and activates the new key. |
| **Previewing key retirement** | `./scripts/key_cleanup.sh --dry-run` | Lists retired keys eligible for deletion without modifying disk or `.env`. |
| **Retiring expired keys (after TTL + leeway)** | `./scripts/key_cleanup.sh` | Deletes non-active keys older than 15 minutes and removes stale `PREVIOUS_*` entries from `.env`. |
| **Running verification & rotation tests** | `./scripts/run_tests.sh` | Builds and executes all test suites (including isolated temporary key rotation tests in `tests/test_key_rotation.cpp`). |
