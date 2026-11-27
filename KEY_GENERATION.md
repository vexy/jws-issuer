# Keys generation
After `opensll` is installed, run this from your terminal:

```bash
openssl genpkey -algorithm Ed25519 -out private_key.pem
openssl pkey -in ed25519_private.pem -pubout -out public_key.pem
```

Make sure to use `Homebrew openssl` you installed previously. On some MacOS platform, system would default to using `LibreSSL` that doesn't support Ed25519.

> [!IMPORTANT]
> After the keys are generated, add them to `.env` file, so the `main.cpp` could autimatically load them.

Example `.env`:
```
# keys:
PRIVATE_KEY_PATH=private_key.pem
PUBLIC_KEY_PATH=public_key.pem

# ... other .env vars
```

Or just use [`gen_keys.sh`](gen_keys.sh) script to achieve the same.