#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Manuel - EA7JRS
# The version the firmware shows (src/version.h) is the one the documents are written for: the README's title, the
# release notes' title, the manuals' and the checklist's. (2.1.23 went to main with the documents at 2.1.23 and the
# firmware still saying 2.1.22.)
v=$(sed -n 's/^#define WAVEXPLUS_VERSION "\([^"]*\)".*/\1/p' src/version.h); fails=0; n=0
has() { n=$((n+1)); if grep -q -F -- "$2" "$1"; then echo "ok   $1"; else echo "FAIL $1: no \"$2\""; fails=$((fails+1)); fi; }
case "$v" in *-*) echo "version $v: a test build, the documents are not checked"; exit 0;; esac
has README.md "(v$v)"
has README.md "## Novedades de la $v"
has docs/aprsplus/RELEASE_NOTES.md "# WAVE-X+ $v "
has docs/aprsplus/RELEASE_NOTES.md "## $v"
has docs/aprsplus/es/MANUAL_USUARIO.md "# WAVE-X+ $v "
has docs/aprsplus/en/USER_MANUAL.md "# WAVE-X+ $v "
has docs/aprsplus/es/GUIA_APRS.md "# WAVE-X+ $v:"
has docs/aprsplus/en/APRS_GUIDE.md "# WAVE-X+ $v:"
has docs/aprsplus/README.md "WAVE-X+ $v "
has docs/TEST_CHECKLIST.md "Versión del firmware: **$v**"
echo "version $v: $n checks, $fails failed"; [ $fails = 0 ]
