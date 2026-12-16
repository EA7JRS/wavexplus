#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
"""Sign WAVE-X+ release artifacts with Ed25519 (OpenSSL) and generate SHA256SUMS.txt + manifest.json."""
import argparse, base64, hashlib, json, os, subprocess, sys, tempfile
from datetime import datetime, timezone

def sha256_file(path):
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()

def openssl_sign(key_path, infile, sigfile):
    subprocess.run(
        ["openssl", "pkeyutl", "-sign", "-inkey", key_path, "-rawin", "-in", infile, "-out", sigfile],
        check=True
    )

def openssl_verify(pub_path, infile, sigfile):
    subprocess.run(
        ["openssl", "pkeyutl", "-verify", "-pubin", "-inkey", pub_path, "-rawin", "-in", infile, "-sigfile", sigfile],
        check=True
    )

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--dir", required=True, help="Directory with release artifacts")
    ap.add_argument("--version", required=True)
    ap.add_argument("--pubkey", default="SIGNING_KEY.pub")
    ap.add_argument("--key-file", default=None, help="Private key PEM path (or use WAVEX_SIGNING_KEY env)")
    args = ap.parse_args()

    key_env = os.environ.get("WAVEX_SIGNING_KEY", "").strip()
    if not args.key_file and not key_env:
        print("[ERROR] Provide --key-file or set WAVEX_SIGNING_KEY environment variable.", file=sys.stderr)
        sys.exit(2)

    tmp_key = None
    try:
        if args.key_file:
            key_path = args.key_file
        else:
            fd, tmp_key = tempfile.mkstemp(prefix="wavex_key_", suffix=".pem")
            with os.fdopen(fd, "w", encoding="utf-8") as f:
                f.write(key_env + ("\n" if not key_env.endswith("\n") else ""))
            os.chmod(tmp_key, 0o600)
            key_path = tmp_key

        files = sorted(
            fn for fn in os.listdir(args.dir)
            if os.path.isfile(os.path.join(args.dir, fn))
            and not fn.endswith(".sig")
            and fn not in ("SHA256SUMS.txt", "manifest.json", "SIGNING_KEY.pub")
        )
        if not files:
            print("[ERROR] No release files found to sign.", file=sys.stderr)
            sys.exit(1)

        sums_lines = []
        manifest_files = {}
        for fn in files:
            fp = os.path.join(args.dir, fn)
            sigp = fp + ".sig"
            digest = sha256_file(fp)
            sums_lines.append(f"{digest}  {fn}\n")
            openssl_sign(key_path, fp, sigp)
            if os.path.isfile(args.pubkey):
                openssl_verify(args.pubkey, fp, sigp)
            sig_b64 = base64.b64encode(open(sigp, "rb").read()).decode("ascii")
            manifest_files[fn] = {
                "size": os.path.getsize(fp),
                "sha256": digest,
                "sig_file": fn + ".sig",
                "sig_b64": sig_b64,
            }
            print(f"[SIGNED] {fn} ({digest[:16]}...)")

        sums_path = os.path.join(args.dir, "SHA256SUMS.txt")
        with open(sums_path, "w", encoding="utf-8") as f:
            f.writelines(sums_lines)
        openssl_sign(key_path, sums_path, sums_path + ".sig")
        if os.path.isfile(args.pubkey):
            openssl_verify(args.pubkey, sums_path, sums_path + ".sig")

        pub_pem = open(args.pubkey, "r", encoding="utf-8").read().strip() if os.path.isfile(args.pubkey) else ""
        manifest = {
            "project": "WAVE-X+ DM-32UV",
            "version": args.version,
            "algorithm": "Ed25519",
            "signed_at_utc": datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            "public_key_pem": pub_pem,
            "files": manifest_files,
        }
        with open(os.path.join(args.dir, "manifest.json"), "w", encoding="utf-8") as f:
            json.dump(manifest, f, indent=2)
        print(f"[OK] Signed {len(files)} artifact(s) + SHA256SUMS.txt + manifest.json")
    finally:
        if tmp_key and os.path.exists(tmp_key):
            os.remove(tmp_key)

if __name__ == "__main__":
    main()
