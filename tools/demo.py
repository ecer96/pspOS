"""Genera el ícono de la app y juegos/apps de prueba para PPSSPP.

Uso:
  python3 tools/demo.py icon  <salida.png>
  python3 tools/demo.py demo  <memstick> <data.psp>
"""
import os
import struct
import subprocess
import sys
import zlib

BIN = os.path.expanduser("~/pspdev/bin")

DEMOS = [
    ("DEMO01", "Mundo Abierto", "EG", (255, 120, 80), (120, 40, 160)),
    ("DEMO02", "Carreras Turbo", "EG", (255, 210, 60), (220, 60, 60)),
    ("DEMO03", "Puzzle Zen", "EG", (90, 220, 170), (30, 90, 160)),
    ("DEMO04", "Aventura Retro", "ME", (200, 200, 220), (60, 60, 90)),
    ("DEMO05", "Música", "MG", (255, 110, 200), (90, 60, 220)),
    ("DEMO06", "Lector de cómics", "MG", (120, 200, 255), (40, 70, 140)),
    ("DEMO07", "Explorador de archivos", "MG", (255, 190, 120), (150, 80, 40)),
    ("DEMO08", "Emulador clásico", "MG", (160, 255, 140), (30, 120, 80)),
]


def png(path, w, h, c1, c2):
    rows = b""
    for y in range(h):
        row = b"\x00"
        for x in range(w):
            t = (x / w + y / h) / 2
            px = [int(a + (b - a) * t) for a, b in zip(c1, c2)]
            # Círculo claro para que no sea un degradado plano
            dx, dy = x - w * 0.7, y - h * 0.4
            if dx * dx + dy * dy < (h * 0.28) ** 2:
                px = [min(255, v + 70) for v in px]
            row += bytes(px + [255])
        rows += row

    def chunk(tag, data):
        c = tag + data
        return struct.pack(">I", len(data)) + c + struct.pack(">I", zlib.crc32(c))

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 6, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(rows, 9)))
        f.write(chunk(b"IEND", b""))


def demo(memstick, data_psp):
    tmp = os.path.join(memstick, "PSP", "GAME", "_tmp")
    os.makedirs(tmp, exist_ok=True)
    for folder, title, cat, c1, c2 in DEMOS:
        out = os.path.join(memstick, "PSP", "GAME", folder)
        os.makedirs(out, exist_ok=True)
        sfo, icon = os.path.join(tmp, "PARAM.SFO"), os.path.join(tmp, "ICON0.PNG")
        subprocess.run([f"{BIN}/mksfoex", "-s", f"CATEGORY={cat}", title, sfo], check=True)
        png(icon, 144, 80, c1, c2)
        subprocess.run([f"{BIN}/pack-pbp", os.path.join(out, "EBOOT.PBP"), sfo, icon,
                        "NULL", "NULL", "NULL", "NULL", data_psp, "NULL"],
                       check=True, stdout=subprocess.DEVNULL)
    for f in os.listdir(tmp):
        os.remove(os.path.join(tmp, f))
    os.rmdir(tmp)


if __name__ == "__main__":
    if sys.argv[1] == "icon":
        png(sys.argv[2], 144, 80, (110, 140, 255), (40, 20, 90))
    else:
        demo(sys.argv[2], sys.argv[3])
