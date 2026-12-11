#!/usr/bin/env python3
"""Revisa la tabla de importaciones de pspos.elf: cada NID de cada librería
tiene que pertenecer a esa librería (según los .a del SDK y los .S propios).
Si psp-fixup-imports mezcla bloques, la PSP no enlaza y da 0x8002013A."""
import glob, os, re, struct, subprocess, sys

def sdk_nids():
    """NID -> librerías, leído de los objetos de importación del SDK y de src/*.S"""
    owner = {}
    for path in glob.glob(os.path.expanduser('~/pspdev/psp/sdk/lib/*.a')) + glob.glob(os.path.expanduser('~/pspdev/psp/lib/*.a')):
        out = subprocess.run(['psp-objdump', '-s', '-j', '.rodata.sceNid', path],
                             capture_output=True, text=True).stdout
        # Cada miembro se llama <Librería>_NNNN.o y trae un solo NID
        lib = None
        lines = out.splitlines()
        for i, line in enumerate(lines):
            m = re.match(r'^(\w+)_\d{4}\.o:\s+file format', line)
            if m:
                lib = m.group(1)
            elif line.startswith('Contents of section .rodata.sceNid') and lib and i + 1 < len(lines):
                h = lines[i + 1].split()
                if len(h) > 1 and re.fullmatch(r'[0-9a-f]{8}', h[1]):
                    owner.setdefault(struct.unpack('<I', bytes.fromhex(h[1]))[0], set()).add(lib)
    for path in glob.glob('src/*.S'):
        lib = None
        for line in open(path):
            m = re.search(r'(?:IMPORT_START|STUB_START)\s+"(\w+)"', line)
            if m: lib = m.group(1)
            m = re.search(r'IMPORT_FUNC\s+"(\w+)",\s*(0x[0-9A-Fa-f]+)', line)
            if m: owner.setdefault(int(m.group(2), 16), set()).add(m.group(1))
            m = re.search(r'STUB_FUNC\s+(0x[0-9A-Fa-f]+)', line)
            if m and lib: owner.setdefault(int(m.group(1), 16), set()).add(lib)
    return owner

def table(elf):
    d = open(elf, 'rb').read()
    shoff, = struct.unpack_from('<I', d, 0x20)
    es, en, ei = struct.unpack_from('<HHH', d, 0x2E)
    secs = [struct.unpack_from('<IIIIII', d, shoff + i * es) for i in range(en)]
    so = secs[ei][4]
    name = lambda n: d[so + n:d.index(b'\0', so + n)].decode()
    def rd(a, n):
        for s in secs:
            if s[3] and s[3] <= a < s[3] + s[5]:
                return d[s[4] + a - s[3]:s[4] + a - s[3] + n]
    sec = {name(s[0]): s for s in secs}['.lib.stub']
    for i in range(0, sec[5], 20):
        nm, flags, cnt, nids, stubs = struct.unpack_from('<IIIII', d, sec[4] + i)
        lib = rd(nm, 64).split(b'\0')[0].decode()
        fc = cnt >> 16
        yield lib, list(struct.unpack('<%dI' % fc, rd(nids, 4 * fc))) if fc else []

owner = sdk_nids()
bad = 0
seen = set()
for lib, nids in table(sys.argv[1] if len(sys.argv) > 1 else 'pspos.elf'):
    if lib in seen:
        bad += 1
        print('MAL  %-28s está en dos bloques: juntar sus funciones en un solo .S' % lib)
    seen.add(lib)
    wrong = [n for n in nids if n in owner and lib not in owner[n]]
    if wrong:
        bad += 1
        print('MAL  %-28s' % lib, ' '.join('%08X(%s)' % (n, '/'.join(sorted(owner[n]))) for n in wrong))
print('tabla OK' if not bad else '%d librerías con NIDs ajenos' % bad)
sys.exit(1 if bad else 0)
