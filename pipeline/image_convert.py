import os
from PIL import Image

src = "./resources/"
for root, dirs, files in os.walk(src):
    for f in files:
        if f.lower().endswith((".jpg", ".jpeg")):
            path = os.path.join(root, f)
            img = Image.open(path).convert("RGBA")
            out = os.path.splitext(path)[0] + ".png"
            img.save(out, "PNG")
            print("converted", path, "to", out)
