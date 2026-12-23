"""Shows the dog without the keyboard: python3 tools/sim.py out.png scene[:frames[:ms]]...   (or out.gif with one scene)
A scene is a list of words, see sim.c: adult-claude-typing, birthday, newyear, mute-splash..."""
import os, subprocess, sys, tempfile
from PIL import Image, ImageDraw

here = os.path.dirname(os.path.abspath(__file__))
binary = os.path.join(tempfile.mkdtemp(), "sim")
subprocess.run(["cc", "-O1", "-g", "-fsanitize=address,undefined", "-w", "-o", binary, f"{here}/sim.c", f"{here}/../matrx3/pet/pet.c"], check=True)


def frames(scene, count, step):
    raw = subprocess.run([binary, scene, str(count), str(step)], check=True, capture_output=True).stdout
    size = 240 * 135 * 2
    for i in range(count):
        part = bytearray(raw[i * size:(i + 1) * size])
        part[0::2], part[1::2] = part[1::2], part[0::2]
        yield Image.frombytes("RGB", (240, 135), bytes(part), "raw", "BGR;16")


out, scenes = sys.argv[1], [a.split(":") + ["1", "500"][a.count(":"):] for a in sys.argv[2:]]
scenes = [(s, int(n), int(ms)) for s, n, ms in scenes]
if out.endswith(".gif"):
    s, n, ms = scenes[0]
    images = [f.resize((720, 405), 0) for f in frames(s, n, ms)]
    images[0].save(out, save_all=True, append_images=images[1:], duration=ms, loop=0)
else:
    tiles = [(s, f) for s, n, ms in scenes for f in frames(s, n, ms)]
    cols = 4
    sheet = Image.new("RGB", (cols * 490, (len(tiles) + cols - 1) // cols * 290), "#777777")
    for i, (s, f) in enumerate(tiles):
        x, y = i % cols * 490 + 5, i // cols * 290 + 3
        sheet.paste(f.resize((480, 270), 0), (x, y))
        ImageDraw.Draw(sheet).text((x + 2, y + 271), s, fill="white")
    sheet.save(out)
