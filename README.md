<p align="center">
  <img src="assets/jws-logo.png" alt="JWS - JSON Web Signature" width="220" />
</p>

<h1 align="center">JWS Issuer (EdDSA / Ed25519)</h1>

<p align="center">
  A lightweight C++20 demo for signing and verifying JSON Web Signatures (RFC 7515) using the <strong>EdDSA (Ed25519)</strong> algorithm on macOS.
</p>

# $\color{green}{\text{JWS Issuer (EdDSA / Ed25519)}}$ $\color{orange}{\text{by}}$ $\color{blue}{\text{Vexy}}$
This repo contains simple code snippet for creating, signing and verifying JWS signatures.  
JWT claims and other parameters are read from `.env` file, allowing easy customization and future expansion.

> [!NOTE]
> This is `macOS` codebase that *should* work on Linux. Right now, `Windows` systems are not supported.  
> _Feel free to contribute and make this codebase available on Windows as well_

## Project setup

On MacOS platforms, [Homebrew](https://brew.sh/) is used to manage dependencies.

### Dependencies
After cloning the repo, following dependencies should be installed:

- `openssl@3`
- `jwt-cpp`

For `openssl@3` following terminal command should work:

```bash
brew install openssl@3
```

`jwt-cpp` is handled inside [CMakeLists.txt](CmakeLists.txt) and is directly fetched from [official GitHub repository](https://github.com/Thalhammer/jwt-cpp).

### Helper scripts
[scripts](/scripts) folder contains several usefull scripts:
  - `build.sh` - used for project deps installation, test setup and project build
  - `gen_keys.sh` - used for generating private/public keypairs used for signing and verification
  - `run_tests.sh` - executes project test suite

#### Key generation
> [!IMPORTANT]
> You must generate your Ed25519 key pair before running the demo. The application expects ed25519_private.pem and ed25519_public.pem (or custom paths configured in .env) to exist on disk.

You can create keys manually, or use `gen_keys.sh` script. See [KEY_GENERATION](KEY_GENERATION.md) file for more information.

#### Build & run
Standalone [build.sh script](scripts/build.sh) is used for building purposes. Just run from your terminal:  

```bash
./scripts/build.sh
```
After the build completes, you can run the project:
```bash
./build/jws_mac_demo
```

# Contributing
Contributing is open to everyone and much appreciated 🙏  
Fork the repo and create PR when you're ready.  
That's it ! No further contributing guidelines are in place.

# License
Licensed under [MIT License](LICENSE)  
Copyright © 2026 [Vexy](https://github.com/vexy)  
PGP: `5BC7030EA0380EA4BB8A470E9F4475B4CF37D56A`