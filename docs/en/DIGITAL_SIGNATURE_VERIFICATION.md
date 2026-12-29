# Digital Signature Verification — WAVE-X+ DM-32UV

Every official **WAVE-X+** build published from `EA7JRS/wavexplus` ships with two cryptographic integrity layers:

1. **Ed25519 Digital Signature (RFC 8032):** `.bin`, `.html`, and `SHA256SUMS.txt` artifacts are signed in GitHub Actions with the `EA7JRS` release key (`WAVEX_SIGNING_KEY`). The matching public key is published in the repository root as `SIGNING_KEY.pub`.
2. **Sigstore Build Provenance Attestation (`actions/attest-build-provenance`):** cryptographically links each binary to the exact Git commit and GitHub Actions workflow run that produced it.
3. **In-Browser Web Crypto Verification:** the web installer at `https://ea7jrs.github.io/wavexplus/` automatically verifies the hosted `.bin` signature and provides a **Verify local .bin** button before flashing.

## Manual Verification on PC

```bash
# OpenSSL (Linux / macOS / MSYS2 / Git Bash)
openssl pkeyutl -verify -pubin -inkey SIGNING_KEY.pub -rawin \
  -in wavexplus-dm32-<version>-baofeng.bin \
  -sigfile wavexplus-dm32-<version>-baofeng.bin.sig

# Repository helper script
python3 tools/verify_release.py --file wavexplus-dm32-<version>-baofeng.bin --pubkey SIGNING_KEY.pub

# Sigstore attestation via GitHub CLI
gh attestation verify wavexplus-dm32-<version>-baofeng.bin --repo EA7JRS/wavexplus
```

> **Hardware note:** the stock Baofeng DM-32UV bootloader (`BFUV32-V2`) does not support user-enrolled Secure Boot keys. Always verify the signature on your PC or in the web installer **before** flashing the radio.
