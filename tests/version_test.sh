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
has docs/RELEASE_NOTES.md "# WAVE-X+ $v "
has docs/RELEASE_NOTES.md "## $v"
has docs/es/MANUAL_USUARIO.md "# WAVE-X+ $v "
has docs/en/USER_MANUAL.md "# WAVE-X+ $v "
has docs/es/GUIA_APRS.md "# WAVE-X+ $v:"
has docs/en/APRS_GUIDE.md "# WAVE-X+ $v:"
has docs/README.md "WAVE-X+ $v "
has docs/dev/TEST_CHECKLIST.md "Versión del firmware: **$v**"
has docs/es/ESPECIFICACIONES.md "# WAVE-X+ $v "
has docs/en/SPECIFICATIONS.md "# WAVE-X+ $v "
has docs/es/FUNCIONES.md "# WAVE-X+ $v "
has docs/en/FUNCTIONS.md "# WAVE-X+ $v "
has docs/es/TABLA_TXRX_MODOS_DM32.md "(WAVE-X+ $v)"
has docs/en/TXRX_FREQUENCIES_MODES_DM32.md "(WAVE-X+ $v)"
has docs/es/TARJETA_QR_ICE_E_IDIOMAS.md "WAVE-X+ $v"
has docs/en/QR_ICE_CARD_AND_LANGUAGES.md "WAVE-X+ $v"
echo "version $v: $n checks, $fails failed"; [ $fails = 0 ]
