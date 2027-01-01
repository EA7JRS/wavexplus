# SPDX-License-Identifier: GPL-3.0-or-later
# Modifications Copyright (C) 2026 Manuel - EA7JRS
# WaveX for the Baofeng DM-32
#   make            firmware: build/wavex-dm32.bin (raw image for 0x0300C000) and build/wavex-dm32-baofeng.bin
#   make sim        the PC simulator: build/sim
#   make test       the APRS tests on the PC (AX.25, FX.25, IL2P, the AFSK demodulator, the APRS formats)
#   make demo       build and serve the local browser emulator
TC     ?= $(HOME)/tc/csky-elf/bin/csky-elf-
DEMO_PORT ?= 8766
CC      = $(TC)gcc
OBJCOPY = $(TC)objcopy
SIZE    = $(TC)size
CFLAGS  = $(EXTRA) -DC2_SCRATCH_EXTERNAL -mcpu=ck803s -Os -g -ffunction-sections -fdata-sections -Wall -Wextra -Wno-unused-parameter \
          -ffreestanding -fno-builtin -std=gnu11 -fno-jump-tables
# EA7JRS: -fno-jump-tables: 2 KB less (a switch as compares; the signal path keeps its tables, below)
LDFLAGS = -nostdlib -nostartfiles -Wl,--gc-sections -Wl,-Map=build/wavex-dm32.map -T src/link.ld
SRC     = src/start.S src/irq.S src/cpuprobe.S src/mini.c src/main.c src/led.c src/boot.c src/board.c src/xip.c src/lcd.c src/keys.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/tonefind.c src/selcall.c src/rf.c src/bcast.c src/rds.c src/radio.c src/ssdv.c src/ssdvtx.c src/rs8.c src/chans.c src/track.c src/flash.c src/cal.c src/c7000.c src/settings.c src/repeaters.c src/aprs.c src/afsk.c src/afsk12.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/codec.c src/ambe.c src/dmr.c src/voice.c src/fsk4.c src/nxdn.c src/p25.c src/p25p2r.c src/p25p2/p25p2_dem.c src/p25p2/p25p2_frm.c src/p25p2/p25p2_rx.c src/p25p2/p25p2_burst.c src/p25p2/p25p2_mac.c src/p25p2/p25p2_scramble.c src/p25p2/rs63.c src/p25p2/gf64.c src/p25fec.c src/p25tx.c src/phy.c src/nxdnfec.c src/nxdntx.c src/analog.c src/ysf.c src/ysftx.c src/conceal.c src/wxtext.c src/crypt.c src/iddb.c src/net.c src/port.c src/pcread.c src/hotspot.c src/rf/dmrFec.c src/rf/dmr_lc.c src/rf/dmrDataFrame.c src/t3.c src/m17.c src/m17meta.c src/dstar.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe2400_tab.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c src/mbe/mbe_synth.c src/mbe/mbe_tab.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_tab.c src/mbe/imbe_dec.c src/bandplan.c src/b406.c src/ibp.c src/dsc.c src/ysf_gps.c src/dprs.c src/dmr_gps.c src/dlog.c src/dlog_watch.c src/sinad.c src/nmea_gen.c src/ais.c src/golay_soft.c src/xplus.c src/adsp.c src/inbox.c src/qr.c src/card.c src/lang.c src/cwkeyer.c src/tgdb.c src/symdb.c src/vordb.c $(TETRA_SRC)
IMBE    = $(wildcard src/imbe/*.c)
# EA7JRS: TETRA receive, from M17Forge (src/tetra/README.md)
TETRA_SRC = src/tetra/tetra_fm.c src/tetra/tetra_iq.c src/tetra/tetra_code.c src/tetra/tetra_dl.c src/tetra/tetra_burst.c src/tetra/tetra_dmo.c src/tetra/tetra_tea.c src/tetra/tetra_follow.c src/tetra/tetra_rx.c src/tetra/tetra_scan.c src/tetra/tetra_mem.c src/tetra/tetra_speech.c src/tetra/tetra_acelp.c src/tetra/tetra_tables.c
TETRA_FAST = $(filter-out src/tetra/tetra_tables.c,$(TETRA_SRC))
# EA7JRS: the signal path built for speed (-O2) and the rest for size (-Os). The demodulators, the FEC and the
# vocoders run all the time in the digital modes (Radio check's DSP %: half the CPU on P25), and the flash has room
# (+12 KB). Loops are not turned into calls to mini.c's byte-at-a-time memset / memcpy
# (1.5: not the DMR path, which stays built as in 1.4: dmr.c, ambe.c, rf/dmrFec.c and the speaker side, voice.c)
FAST    = src/fsk4.c src/golay_soft.c src/p25.c src/p25fec.c src/p25tx.c src/phy.c src/nxdn.c src/nxdnfec.c src/nxdntx.c \
          src/conceal.c src/m17.c src/dstar.c src/ysf.c src/ysftx.c src/afsk.c src/afsk12.c src/fsk48.c \
          src/analog.c src/gfx.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c \
          src/mbe/mbe2400.c src/mbe/mbe2400_frame.c src/mbe/mbe_dsp.c src/mbe/mbe_est.c src/mbe/mbe_q.c \
          src/mbe/mbe_synth.c src/mbe/golay.c src/mbe/imbe_enc.c src/mbe/imbe_dec.c \
          $(TETRA_FAST)
FASTOBJ = $(patsubst src/%.c,build/fast/%.o,$(FAST))

all: build/wavex-dm32.bin build/wavex-dm32-baofeng.bin

# the IMBE vocoder (third-party, GPL-3.0): its own object, warnings off
build/imbe.o: $(IMBE) src/imbe/*.h | build
	# one unit at -O2: the many small fixed-point helpers (basicop2.c) inline into the vocoder's loops
	cat $(IMBE) > build/imbe_all.c
	# EA7JRS: a section per function and per object, so that the linker drops the half nobody calls (the encoder:
	# P25 and YSF VW transmit with src/mbe/imbe_enc.c since 1.1.2). 20 KB of flash
	$(CC) -mcpu=ck803s -O2 -ffunction-sections -fdata-sections -ffreestanding -std=gnu11 -w -Isrc/imbe -c -o $@ build/imbe_all.c

build/fast/%.o: src/%.c src/*.h | build
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -O2 -fjump-tables -fno-tree-loop-distribute-patterns -Wno-maybe-uninitialized -c -o $@ $<

build/wavex-dm32.elf: $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o src/*.h src/*.inc | build
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(filter-out $(FAST),$(SRC)) $(FASTOBJ) build/imbe.o -lgcc
	$(SIZE) $@

build/wavex-dm32.bin: build/wavex-dm32.elf
	$(OBJCOPY) -O binary $< $@

# The Baofeng firmware file layout: "BFUV32-V2", 0xFF to 0xFD, "END", then the image at 0x100
build/wavex-dm32-baofeng.bin: build/wavex-dm32.bin
	python3 -c "import sys; h=bytearray(b'\xff'*256); h[0:9]=b'BFUV32-V2'; h[0xFD:0x100]=b'END'; \
	open('$@','wb').write(bytes(h)+open('$<','rb').read())"

# the simulator's sources (also what tests/fuzz_rx.sh builds under the sanitizers)
SIM_SRC = sim/sim.c sim/sim_hw.c src/rds.c src/gfx.c src/ui.c src/gps.c src/geo.c src/region.c src/tonefind.c src/selcall.c src/radio.c src/ssdv.c src/ssdvtx.c src/rs8.c src/chans.c src/track.c src/settings.c src/repeaters.c src/aprs.c src/m17meta.c src/afsk.c src/afsk12.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c src/aprs_fmt.c src/pocsag.c src/flex.c src/same.c src/sstv.c src/sstvtx.c src/sats.c src/sgp4.c src/fmath.c src/mini.c src/analog.c src/wxtext.c src/crypt.c src/t3.c src/boot.c src/iddb.c src/pcread.c src/bandplan.c src/b406.c src/ibp.c src/dsc.c src/dlog.c src/sinad.c src/nmea_gen.c src/ais.c src/dprs.c src/xplus.c src/adsp.c src/inbox.c src/qr.c src/card.c src/lang.c src/cwkeyer.c src/tgdb.c src/symdb.c src/vordb.c
FUZZ_SRC = $(SIM_SRC) src/ysf_gps.c src/dmr_gps.c $(TETRA_SRC)
sim: | build
	gcc $(EXTRA) -O1 -Wall -Wextra -Wno-unused-parameter -o build/sim $(SIM_SRC) $(TETRA_SRC)

APRS_TEST = src/ax25.c src/fx25.c src/il2p.c src/afsk.c src/afsk12.c src/fsk48.c src/aprs_fmt.c
# EA7JRS: the WA8LMF TNC Test CD through the APRS receiver (tests/tnc_cd_test.c says how to make its tracks)
tnccd: | build
	gcc -O2 -Wall -Wextra -Isrc -o build/tnc_cd_test tests/tnc_cd_test.c src/afsk.c src/ax25.c src/fx25.c src/il2p.c

# The tests that run on the PC (the ones that need other projects' reference code are not here)
test: sim
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_test tests/aprs_test.c tests/aprs_fmt_test.c $(APRS_TEST) -lm
	./build/aprs_test
	# EA7JRS: APRS 1200 weak-signal, the ported RT-880G decoder (afsk12.c, 8->12 resampled) vs the old afsk.c, same noisy audio
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/afsk12_test tests/afsk12_test.c src/afsk.c src/afsk12.c src/ax25.c src/fx25.c src/il2p.c -lm
	./build/afsk12_test
	# EA7JRS: APRS FSK 4800 (G3RUH) weak-signal, the ported RT-880G decoder (g3ruh) vs the old fsk48.c, on the trackers' line
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/g3ruh_test tests/g3ruh_test.c src/fsk48.c src/afsk12.c src/ax25.c src/fx25.c src/il2p.c -lm
	./build/g3ruh_test
	# EA7JRS: APRS FSK 4800 (2FSK, the APRS LoRa+ trackers' G3RUH conventions) against generated signals and the trackers' encoder
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/fsk48_test tests/fsk48_test.c src/fsk48.c src/ax25.c src/fx25.c src/il2p.c -lm
	./build/fsk48_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_core_test tests/aprs_core_test.c src/aprs.c src/ais.c src/dprs.c src/gps.c src/geo.c src/fmath.c src/region.c src/tonefind.c $(APRS_TEST) -lm
	./build/aprs_core_test
	# EA7JRS: the APRS vectors shared by the whole ecosystem (EA7JRS/aprs-core, vectors/aprs.tsv)
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/aprs_vectors_test tests/aprs_vectors_test.c src/aprs_fmt.c src/ax25.c src/fx25.c src/il2p.c -lm
	./build/aprs_vectors_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/gps_test tests/gps_test.c src/gps.c
	./build/gps_test
	gcc -O2 -Wall -Wextra -Isrc -o build/geo_test tests/geo_test.c src/geo.c -lm
	./build/geo_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tonefind_test tests/tonefind_test.c src/tonefind.c -lm
	./build/tonefind_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sinad_test tests/sinad_test.c src/sinad.c -lm
	./build/sinad_test
	python3 tools/traza.py --autoprueba
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/pocsag_test tests/pocsag_test.c src/pocsag.c src/mini.c
	./build/pocsag_test
	gcc -O2 -Wall -Wextra -Wno-missing-field-initializers -DSATS_TEST -Isrc -o build/sats_test tests/sats_test.c src/sats.c src/sgp4.c -lm
	./build/sats_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tle_blob_test tests/tle_blob_test.c src/sats.c src/sgp4.c -lm
	./build/tle_blob_test
	gcc -O2 -Wall -Wextra -Isrc -o build/region_test tests/region_test.c src/region.c
	./build/region_test
	gcc -O2 -Wall -Wextra -Isrc -o build/same_test tests/same_test.c src/same.c src/mini.c
	./build/same_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/elt_test tests/elt_test.c src/analog.c -lm
	./build/elt_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/vorcw_test tests/vorcw_test.c src/analog.c -lm
	./build/vorcw_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/cwpitch_test tests/cwpitch_test.c src/analog.c -lm
	./build/cwpitch_test
	gcc -O2 -Wall -Wextra -Isrc -o build/led_test tests/led_test.c src/led.c
	./build/led_test
	gcc -O2 -Wall -Wextra -Isrc -o build/dstar_gw_test tests/dstar_gw_test.c src/dstar.c src/fsk4.c -lm
	./build/dstar_gw_test
	gcc -O2 -Wall -Wextra -Isrc -o build/fmpre_test tests/fmpre_test.c
	./build/fmpre_test
	gcc -O2 -Wall -Wextra -Isrc -o build/rds_test tests/rds_test.c src/rds.c
	./build/rds_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Wno-int-to-pointer-cast -Isrc -o build/voice_test tests/voice_test.c -lm
	./build/voice_test
	gcc -O2 -Wall -Wextra -Isrc -o build/adsp_test tests/adsp_test.c src/adsp.c -lm
	./build/adsp_test
	gcc -O2 -Wall -Wextra -Isrc -o build/inbox_test tests/inbox_test.c src/inbox.c
	./build/inbox_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ssdv_test tests/ssdv_test.c src/ssdv.c src/rs8.c -lm
	./build/ssdv_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ssdvtx_test tests/ssdvtx_test.c src/ssdvtx.c src/ssdv.c src/rs8.c -lm
	./build/ssdvtx_test
	gcc -O2 -Wall -Wextra -Isrc -o build/sstvtx_test tests/sstvtx_test.c src/sstvtx.c src/sstv.c -lm
	./build/sstvtx_test
	gcc -O2 -Wall -Wextra -Isrc -o build/selcall_test tests/selcall_test.c src/selcall.c -lm
	./build/selcall_test
	gcc -O1 -w -Isrc -o build/rf_test tests/rf_test.c src/region.c
	./build/rf_test
	# EA7JRS: the text with the UV-32s: the symbols of one and of two packets (2.1.43: a queue of bits)
	gcc -O1 -w -Isrc -o build/wxtext_test tests/wxtext_test.c src/inbox.c src/mini.c
	./build/wxtext_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/mdc_test tests/mdc_test.c src/analog.c src/mini.c -lm
	./build/mdc_test
	gcc -O1 -Wall -Wextra -Isrc -o build/dmr_rules_test tests/dmr_rules_test.c
	./build/dmr_rules_test
	gcc -O1 -Wall -Wextra -Isrc -o build/asl_test tests/asl_test.c
	./build/asl_test
	gcc -O1 -Wall -Wextra -Isrc -o build/air_names_test tests/air_names_test.c
	./build/air_names_test
	gcc -O1 -w -Isrc -o build/m17_loop tests/m17_loop.c src/m17.c src/m17meta.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17_loop
	gcc -O1 -w -Isrc -o build/m17_end_test tests/m17_end_test.c src/m17.c src/m17meta.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17_end_test
	gcc -O1 -w -Isrc -o build/m17_packet_test tests/m17_packet_test.c src/m17.c src/m17meta.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17_packet_test
	gcc -O1 -w -Isrc -o build/m17_packet_air_test tests/m17_packet_air_test.c src/m17.c src/m17meta.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17_packet_air_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/m17meta_test tests/m17meta_test.c src/m17meta.c src/m17.c src/golay_soft.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/mini.c -lm
	./build/m17meta_test
	gcc -O1 -w -Isrc -o build/chans_test tests/chans_test.c src/chans.c src/mini.c
	./build/chans_test
	gcc -O1 -w -Isrc -o build/dmr_host tests/dmr_host.c tests/dmr_host_c7.c src/dmr_gps.c
	./build/dmr_host
	gcc -O1 -w -Isrc -o build/conceal_test tests/conceal_test.c tests/conceal_stubs.c src/conceal.c src/p25.c src/p25fec.c src/ambe.c src/golay_soft.c src/mini.c
	./build/conceal_test
	gcc -O1 -w -Isrc -o build/txpace_test tests/txpace_test.c src/p25tx.c src/p25fec.c src/mbe/*.c src/mini.c -lm
	./build/txpace_test
	gcc -O1 -w -Isrc -o build/nxdn_loop tests/nxdn_loop.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/fsk4.c src/ambe.c src/golay_soft.c src/conceal.c src/mini.c -lm
	./build/nxdn_loop
	gcc -O2 -w -DM17_TEST -DNXDN_TEST -DYSF_TEST -Isrc -o build/dig_air_test tests/dig_air_test.c src/m17.c src/m17meta.c src/fsk4.c src/c2/codec2_fixed_3200.c src/c2/codec2_hifi_3200_dec.c src/c2/pack.c src/nxdn.c src/nxdntx.c src/nxdnfec.c src/ambe.c src/golay_soft.c src/conceal.c src/ysf.c src/ysf_gps.c src/ysftx.c src/p25fec.c -lm
	./build/dig_air_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/golay_soft_test tests/golay_soft_test.c src/golay_soft.c src/ambe.c
	./build/golay_soft_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/ysf_gps_test tests/ysf_gps_test.c src/ysf_gps.c $(APRS_TEST) -lm
	./build/ysf_gps_test
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/ysf_gm_test tests/ysf_gm_test.c src/ysf_gps.c src/ysftx.c src/ambe.c src/golay_soft.c src/conceal.c src/p25fec.c -lm
	./build/ysf_gm_test
	gcc -O2 -w -Isrc -o build/dprs_test tests/dprs_test.c src/dprs.c src/dstar.c src/fsk4.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dprs_test
	gcc -O2 -w -Isrc -o build/dstar_lock_test tests/dstar_lock_test.c src/dstar.c src/fsk4.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dstar_lock_test
	gcc -O2 -w -DDSTAR_TEST -Isrc -o build/dstar_air_test tests/dstar_air_test.c src/dstar.c src/fsk4.c src/golay_soft.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dstar_air_test -c
	gcc -O2 -w -Isrc -o build/dstar_end_test tests/dstar_end_test.c src/dstar.c src/fsk4.c src/golay_soft.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dstar_end_test
	gcc -O2 -Wall -Wextra -Isrc -o build/dmr_gps_test tests/dmr_gps_test.c src/dmr_gps.c
	./build/dmr_gps_test
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/dlog_test tests/dlog_test.c src/dlog.c src/dlog_watch.c
	./build/dlog_test -q
	sh tests/rows_test.sh
	sh tests/scan_test.sh
	sh tests/chmode_test.sh
	sh tests/flex_test.sh
	sh tests/flicker_test.sh
	sh tests/roam_test.sh
	sh tests/keylock_test.sh
	sh tests/call_test.sh
	sh tests/irq_test.sh
	sh tests/vox_test.sh
	gcc -O2 -w -Isrc -o build/sstv_test tests/sstv_test.c src/sstv.c -lm
	./build/sstv_test
	sh tests/autooffs_test.sh
	sh tests/cw_test.sh
	sh tests/cwb_test.sh
	sh tests/version_test.sh
	sh tests/xip_test.sh
	sh tests/dual_test.sh
	sh tests/dgid_test.sh
	sh tests/dstar_refl_test.sh
	sh tests/msgalert_test.sh
	sh tests/aprsdup_test.sh
	sh tests/dmrplus_test.sh
	sh tests/dscapp_test.sh
	sh tests/marine_test.sh
	node tools/test_vor.mjs
	gcc -O2 -Wall -Wextra -Isrc -o build/vordb_test tests/vordb_test.c src/vordb.c src/geo.c src/fmath.c -lm
	./build/vordb_test
	sh tests/vor_test.sh
	sh tests/beaconkey_test.sh
	sh tests/aprsbusy_test.sh
	gcc -O1 -Wall -Wextra -Isrc -o build/gfx_pack_test tests/gfx_pack_test.c
	./build/gfx_pack_test
	gcc -O2 -Wall -Wextra -Itools -o build/syms_dump tools/syms_dump.c
	./build/syms_dump build/aprs_syms.bin
	gcc -O1 -Wall -Wextra -Isrc -o build/symdb_test tests/symdb_test.c src/symdb.c
	./build/symdb_test build/aprs_syms.bin
	node tools/test_syms.mjs build/aprs_syms.bin
	node tools/test_codecslot.mjs
	sh tests/symbols_test.sh
	gcc -O2 -Wall -Wextra -Wno-unused-parameter -Isrc -o build/p25p2_test tests/p25p2_test.c src/p25p2/*.c src/p25p2r.c src/ambe.c src/golay_soft.c src/conceal.c -lm
	./build/p25p2_test
	node tools/test_sats.mjs
	python3 tools/make_ssdv_enc.py   # EA7JRS: regenerate the installer's SSDV encoder from the C tables, then round-trip it
	gcc -O2 -w -Isrc -o build/ssdv_dec_harness tests/ssdv_dec_harness.c src/ssdv.c src/rs8.c -lm
	node tools/test_ssdv_enc.mjs
	sh tests/sataprs_test.sh
	sh tests/widetap_test.sh
	sh tests/tetra_app_test.sh
	# EA7JRS (TETRA phase 2): M17Forge's TETRA receive (src/tetra) with its own host tests (tests/tetra)
	for t in tetraTest tetraTeaTest tetraFollowTest tetraRxTest tetraVoiceTest tetraDmoTest tetraScanTest; do \
	  gcc -O2 -w -Isrc -Itests/tetra -o build/$$t tests/tetra/$$t.c $(TETRA_SRC) -lm || exit 1; \
	  ./build/$$t > build/$$t.log; r=$$?; tail -1 build/$$t.log; [ $$r = 0 ] || exit 1; done
	gcc -O1 -w -DIMBE_SUM=0xe8b3a585u -DIMBE_AGAIN=0x775524d6u -Isrc -Isrc/imbe -o build/imbe_dec_test tests/imbe_dec_test.c src/imbe/*.c -lm
	./build/imbe_dec_test
	sh tests/nxdn_basics_test.sh
	sh tests/nmeaout_test.sh
	sh tests/aprsfreq_test.sh
	gcc -O2 -w -DYSFTX_TEST -Isrc -o build/wiresx_test tests/wiresx_test.c src/ysf_gps.c src/ysftx.c src/ambe.c src/golay_soft.c src/conceal.c src/p25fec.c -lm
	./build/wiresx_test
	gcc -O2 -Wall -Wextra -DXPLUS_TEST -Isrc -o build/xplus_test tests/xplus_test.c src/xplus.c
	./build/xplus_test
	sh tests/aisin_test.sh
	gcc -O2 -Wall -Wextra -Isrc -o build/bandplan_test tests/bandplan_test.c src/bandplan.c
	./build/bandplan_test
	gcc -O2 -Wall -Wextra -Werror -Isrc -o build/ibp_test tests/ibp_test.c src/ibp.c -lm
	./build/ibp_test
	gcc -O2 -Wall -Wextra -Isrc -o build/b406_test tests/b406_test.c src/b406.c src/dsc.c -lm
	./build/b406_test -c
	gcc -O2 -Wall -Wextra -Isrc -o build/dsc_test tests/dsc_test.c src/dsc.c -lm
	./build/dsc_test
	gcc -O2 -Wall -Wextra -Isrc -o build/cat_test tests/cat_test.c
	./build/cat_test
	gcc -O2 -Wall -Wextra -Isrc -o build/nmea_gen_test tests/nmea_gen_test.c src/nmea_gen.c
	./build/nmea_gen_test
	gcc -O2 -Wall -Wextra -Isrc -o build/ais_test tests/ais_test.c src/ais.c src/fmath.c -lm
	./build/ais_test
	gcc -O2 -w -Isrc -o build/dvdata_test tests/dvdata_test.c src/dstar.c src/fsk4.c src/dprs.c src/ax25.c src/fx25.c src/il2p.c src/mbe/*.c -lm
	./build/dvdata_test
	gcc -O2 -w -DP25_AIRTEST -Isrc -o build/p25_air_test tests/p25_air_test.c src/p25.c src/fsk4.c src/p25fec.c src/golay_soft.c src/conceal.c src/mini.c -lm
	./build/p25_air_test -c
	gcc -O2 -w -DP25_TRUNKTEST -Isrc -o build/p25_trunk_test tests/p25_trunk_test.c src/p25.c src/fsk4.c src/p25fec.c src/golay_soft.c src/conceal.c src/mini.c -lm
	./build/p25_trunk_test
	gcc -O2 -Wall -Wextra -Isrc -o build/qr_test tests/qr_test.c src/qr.c
	./build/qr_test
	gcc -O2 -Wall -Wextra -Isrc -o build/card_test tests/card_test.c src/card.c src/qr.c
	./build/card_test
	gcc -O2 -Wall -Wextra -Isrc -o build/lang_test tests/lang_test.c src/lang.c
	./build/lang_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tgs_test tests/tgs_test.c
	./build/tgs_test
	gcc -O2 -Wall -Wextra -Isrc -o build/tgdb_dump tools/tgdb_dump.c
	./build/tgdb_dump build/tgdb.bin
	gcc -O2 -Wall -Wextra -Isrc -o build/tgdb_test tests/tgdb_test.c src/tgdb.c
	./build/tgdb_test build/tgdb.bin
	gcc -O2 -Wall -Wextra -Isrc -o build/ysf_db_test tests/ysf_db_test.c
	./build/ysf_db_test
	gcc -O2 -Wall -Wextra -Isrc -o build/echolink_db_test tests/echolink_db_test.c
	./build/echolink_db_test
	gcc -O2 -Wall -Wextra -Isrc -o build/cwkeyer_test tests/cwkeyer_test.c src/cwkeyer.c
	./build/cwkeyer_test
	python3 tests/asan_ui.py quick

wasm: | build
	sh wasm/build.sh

demo: wasm
	@echo "Local demo: http://127.0.0.1:$(DEMO_PORT)/local-demo/"
	python3 -u -m http.server $(DEMO_PORT) --bind 127.0.0.1

# EA7JRS: TETRA receive on a recording (tests/tetra/tetra_file.c)
tetrafile: | build
	gcc -O2 -w -Isrc -o build/tetra_file tests/tetra/tetra_file.c $(TETRA_SRC) -lm

build:
	mkdir -p build

clean:
	rm -rf build
.PHONY: all sim test demo asan fuzz clean tnccd

# the whole interface under the sanitizers, in full (a few minutes); "make test" runs the short form
asan:
	python3 tests/asan_ui.py

# EA7JRS: what comes in from the air and the cable, damaged on purpose, under the sanitizers (tests/fuzz_rx.c):
#   make fuzz            a short run (about a minute with the build)
#   sh tests/fuzz_rx.sh 400000 7 aprs-live     a long one: rounds, seed, one reader
#   python3 tests/fuzz_flash.py 8 3          the flash damaged (settings, channels, databases), the interface walked over it: rounds, seed
#   sh tests/fuzz_dig.sh 40 3 1500000        the digital modes with frames that are wrong, and the hotspot's cable: calls, seed, hotspot rounds
fuzz: | build
	sh tests/fuzz_rx.sh 20000 1
	sh tests/fuzz_dig.sh 6 1 200000
	python3 tests/fuzz_flash.py 1 1

# EA7JRS: a variable as make sees it (tools/stack_depth.sh): make -s print-SRC
print-%:
	@echo $($*)
