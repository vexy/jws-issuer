<p align="center">
  <img src="assets/jws-logo.png" alt="JWS - JSON Web Signature" width="220" />
</p>

<h1 align="center">JWS Issuer (EdDSA / Ed25519)</h1>

<p align="center">
  A lightweight C++20 demo for signing and verifying JSON Web Signatures (RFC 7515) using the <strong>EdDSA (Ed25519)</strong> algorithm on macOS.
</p>

# $\color{green}{\text{JWS Issuer (EdDSA / Ed25519)}}$ $\color{orange}{\text{by}}$ $\color{blue}{\text{Vexy}}$
This repo contains a clean C++20 implementation for creating, signing, and verifying JWS tokens with **zero-downtime key rotation** support.  
JWT claims, key identifiers (`kid`), and PEM key paths are loaded automatically from a `.env` file, allowing easy customization and safe key rotation without code changes.

> [!NOTE]
> This is a `macOS` codebase that *should* work on Linux. Right now, `Windows` systems are not supported.  
> _Feel free to contribute and make this codebase available on Windows as well._

## Project Setup

On macOS platforms, [Homebrew](https://brew.sh/) is used to manage system dependencies.

### Dependencies
After cloning the repo, make sure the following dependencies are available:

- `cmake` (3.20+)
- `openssl@3`
- `jwt-cpp` (fetched automatically by CMake)

Install OpenSSL 3 via Homebrew:

```bash
brew install openssl@3
```

`jwt-cpp` is configured inside [CMakeLists.txt](CMakeLists.txt) and is automatically fetched from the [official GitHub repository](https://github.com/Thalhammer/jwt-cpp).

### Helper Scripts
The [scripts](scripts) folder contains helper scripts for key management, building, and testing:
- [`gen_keys.sh`](scripts/gen_keys.sh) — generates versioned Ed25519 key pairs in `keys/`, creates root symlinks, and updates `.env` (including `PREVIOUS_KEY_ID` for zero-downtime rotation)
- [`key_cleanup.sh`](scripts/key_cleanup.sh) — safely retires and removes expired non-active keys (supports `--dry-run`)
- [`build.sh`](scripts/build.sh) — configures CMake, fetches dependencies, and builds the main executable and test binaries
- [`run_tests.sh`](scripts/run_tests.sh) — builds and runs the full CTest verification suite

#### Key Generation & Rotation
> [!IMPORTANT]
> You must generate an Ed25519 key pair before running the demo or tests. The application expects `PRIVATE_KEY_PATH` and `PUBLIC_KEY_PATH` configured in `.env` (or the default `private_key.pem` and `public_key.pem` symlinks) to exist on disk.

Run `gen_keys.sh` to generate your initial keys or rotate to a new key pair:

```bash
./scripts/gen_keys.sh
```

See [KEY_GENERATION.md](KEY_GENERATION.md) for full details on manual key creation, zero-downtime key rotation, and retiring old keys with `key_cleanup.sh`.

#### Build & Run
Run the standalone [build.sh](scripts/build.sh) script from your terminal:

```bash
./scripts/build.sh
```

After the build completes, run the demo executable:

```bash
./build/jws_mac_demo
```

#### Running Tests
Run [run_tests.sh](scripts/run_tests.sh) to compile and execute all unit tests (token lifecycle, tampering detection, claims/expiry validation, and key rotation):

```bash
./scripts/run_tests.sh
```

# Contributing
Contributing is open to everyone and much appreciated 🙏  
Fork the repo and create a PR when you're ready.  
That's it! No further contributing guidelines are in place.

# License
Licensed under [MIT License](LICENSE)  
Copyright © 2026 [Vexy](https://github.com/vexy)  
PGP: `5BC7030EA0380EA4BB8A470E9F4475B4CF37D56A`
