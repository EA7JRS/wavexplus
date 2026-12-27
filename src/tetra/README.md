# TETRA receive (src/tetra)

From **M17Forge** ([pyopower/M17Forge](https://github.com/pyopower/M17Forge), `core/tetra`, commit 45691ca of 26 December
2026, release v26.12.27/28), GPL-3.0-or-later, M17Forge contributors. Each file keeps its own notice; a file changed for
WAVE-X+ says so with "Modifications Copyright (C) 2026 Manuel - EA7JRS". `THIRD_PARTY` lists what M17Forge took from others:
the speech decoder (`tetra_acelp.c`) from mbelib-neo (GPL-2.0-or-later), the Reed-Muller decoder (`tetra_dl.c`) from
tetra-kit (GPL-3), the ciphers (`tetra_tea.c`) from TETRA_crypto (Apache-2.0). `hal_raw.h` is M17Forge's `hal/hal_raw.h`
(C31AG). Not taken: `tetra_netkey.c` (keys in M17Forge's codeplug; WAVE-X+ keeps its own).

Their specification is M17Forge's `docs/spec/tetra.md`. The host tests are theirs too, in `tests/tetra/` (`make test`).

The speech tables belong to ETSI and are not here: `tetra_tables.c` only reserves their room, which the web installer fills
from ETSI's own archive on the user's computer.

Checked on a recording of a real cell (discriminator audio, 54 s): MCC 228, MNC 8889, the main carrier, a group call and
its caller, about 93 % of blocks right (`make tetrafile`, `tests/tetra/tetra_file.c`).
