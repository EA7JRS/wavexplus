#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
"""Verify Ed25519 signature of a WAVE-X+ release artifact."""
import argparse, hashlib, os, subprocess, sys

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--file", required=True)
    ap.add_argument("--sig", default=None)
    ap.add_argument("--pubkey", default="SIGNING_KEY.pub")
    args = ap.parse_args()

    sig = args.sig or (args.file + ".sig")
    if not os.path.isfile(args.file) or not os.path.isfile(sig) or not os.path.isfile(args.pubkey):
        print("[ERROR] Missing file, signature (.sig), or public key.", file=sys.stderr)
        sys.exit(2)

    h = hashlib.sha256(open(args.file, "rb").read()).hexdigest()
    r = subprocess.run(
        ["openssl", "pkeyutl", "-verify", "-pubin", "-inkey", args.pubkey, "-rawin", "-in", args.file, "-sigfile", sig],
        capture_output=True, text=True
    )
    if r.returncode == 0:
        print(f"[VALID] {args.file} (SHA-256: {h}) — Ed25519 signature verified.")
    else:
        print(f"[INVALID] Signature verification FAILED for {args.file}: {r.stderr.strip()}", file=sys.stderr)
        sys.exit(1)

if __name__ == "__main__":
    main()
