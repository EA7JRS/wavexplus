import base64, hashlib, subprocess, sys
b = open('build/wavex-dm32.bin', 'rb').read()
subprocess.check_call(['gcc', '-Isrc', '-o', 'build/layout', 'tools/layout.c'])	# no pointers or 64-bit fields: the same layout as on the radio
layout = subprocess.check_output(['build/layout']).decode()
# EA7JRS: the talkgroup names (src/tgs_db.inc) as the FLASH_TGDB blob, so the installer writes it right after the firmware
subprocess.check_call(['gcc', '-Isrc', '-o', 'build/tgdb_dump', 'tools/tgdb_dump.c'])
subprocess.check_call(['build/tgdb_dump', 'build/tgdb.bin'])
tg = open('build/tgdb.bin', 'rb').read()
# EA7JRS: the APRS symbols' pictures (tools/symdb_pack.h) as the FLASH_SYMS package: the page writes it when the radio lacks it
subprocess.check_call(['gcc', '-Itools', '-o', 'build/syms_dump', 'tools/syms_dump.c'])
subprocess.check_call(['build/syms_dump', 'build/aprs_syms.bin'])
sy = open('build/aprs_syms.bin', 'rb').read()
t = open('tools/flasher-template.html').read()
# EA7JRS: the JPEG->SSDV encoder (tools/ssdv_enc.mjs), inlined so the installer can load an SSDV image to send
enc = open('tools/ssdv_enc.mjs').read().replace('export function encodeSSDV', 'function encodeSSDV')
t = t.replace('__SSDV_ENC_JS__', enc)
t = t.replace('__VERSION__', sys.argv[1]).replace('__B64__', base64.b64encode(b).decode()) \
     .replace('__SHA__', hashlib.sha256(b).hexdigest()).replace('__SIZE__', str(round(len(b) / 1024))) \
     .replace('__TGDB_B64__', base64.b64encode(tg).decode()).replace('__SYMS_B64__', base64.b64encode(sy).decode()).replace('__LAYOUT__', layout)
open('build/wavex-dm32-installer.html', 'w').write(t)
print('installer', len(t), 'tgdb', len(tg), 'symbols', len(sy), layout)
