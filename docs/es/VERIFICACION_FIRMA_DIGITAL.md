# Verificación de Firma Digital — WAVE-X+ DM-32UV

Cada compilación oficial de **WAVE-X+** publicada desde `EA7JRS/wavexplus` incluye doble garantía criptográfica:

1. **Firma digital Ed25519 (RFC 8032):** los archivos `.bin`, `.html` y `SHA256SUMS.txt` se firman en GitHub Actions con la clave privada de `EA7JRS` (`WAVEX_SIGNING_KEY`). La clave pública correspondiente reside en la raíz del repositorio (`SIGNING_KEY.pub`).
2. **Atestación de procedencia Sigstore (`actions/attest-build-provenance`):** certifica criptográficamente qué *commit* y qué flujo de GitHub Actions generó exactamente el binario.
3. **Verificación en el navegador (Web Crypto API):** el instalador alojado en `https://ea7jrs.github.io/wavexplus/` verifica automáticamente la firma Ed25519 del `.bin` y ofrece el botón **Verificar .bin local** antes de flashear.

## Verificación manual en PC

```bash
# OpenSSL (Linux / macOS / MSYS2 / Git Bash)
openssl pkeyutl -verify -pubin -inkey SIGNING_KEY.pub -rawin \
  -in wavexplus-dm32-<version>-baofeng.bin \
  -sigfile wavexplus-dm32-<version>-baofeng.bin.sig

# Script de verificación del repositorio
python3 tools/verify_release.py --file wavexplus-dm32-<version>-baofeng.bin --pubkey SIGNING_KEY.pub

# Atestación Sigstore con GitHub CLI
gh attestation verify wavexplus-dm32-<version>-baofeng.bin --repo EA7JRS/wavexplus
```

> **Nota sobre el hardware:** el bootloader de fábrica del Baofeng DM-32UV (`BFUV32-V2`) no dispone de *Secure Boot* configurable por el usuario. La verificación debe realizarse en el PC o en el instalador web **antes** de escribir el binario en la radio.
