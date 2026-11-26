<p align="center">
  <img src="assets/jws-logo.png" alt="JWS - JSON Web Signature" width="220" />
</p>

# $\color{green}{\text{JWS Issuer}}$ $\color{orange}{\text{by}}$ $\color{blue}{\text{Vexy}}$
This repo contains simple code snippet for creating, signing and verifying JWS signatures.  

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

### Build & Run
Standalone [build.sh script](build.sh) is used for building purposed. Just run from your terminal:  

```bash
build.sh
```

After build completes, you can run the project:
```bash
./build/jws_demo
```

# Contributing
Contributing is open to everyone and much appreciated 🙏  
Fork the repo and create PR when you're ready.  
That's it ! No further contributing guidelines are in place.

# License
Licensed under [MIT License](LICENSE)  
Copyright © 2026 [Vexy](https://github.com/vexy)  
PGP: `5BC7030EA0380EA4BB8A470E9F4475B4CF37D56A`