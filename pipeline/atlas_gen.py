# atlas_gen.py
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
import math

def fnv1a_32(data: bytes) -> int:
    h = 2166136261
    for b in data:
        h ^= b
        h = (h * 16777619) & 0xffffffff
    return h

class ShelfPacker:
    def __init__(self, w: int, h: int, pad: int):
        self.w = w
        self.h = h
        self.pad = pad
        self.x = pad
        self.y = pad
        self.row_h = 0

    def alloc(self, rw: int, rh: int):
        rw += self.pad
        rh += self.pad
        if self.x + rw > self.w:
            self.x = self.pad
            self.y += self.row_h
            self.row_h = 0
        if self.y + rh > self.h:
            return None
        x0 = self.x
        y0 = self.y
        self.x += rw
        self.row_h = max(self.row_h, rh)
        return (x0, y0)

def uv(x: int, y: int, w: int, h: int, aw: int, ah: int):
    u0 = x / aw
    v0 = y / ah
    u1 = (x + w) / aw
    v1 = (y + h) / ah
    return (u0, v0, u1, v1)

def main():
    out_dir = Path("resources/gui")
    out_dir.mkdir(parents=True, exist_ok=True)

    atlas_w = 1024
    atlas_h = 1024
    pad = 2

    font_path = Path("resources/fonts/Inter-Regular.ttf")
    font_px = 32
    font = ImageFont.truetype(str(font_path), font_px)

    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))
    pack = ShelfPacker(atlas_w, atlas_h, pad)
    draw = ImageDraw.Draw(atlas)

    icons = []
    glyphs = []

    # white pixel (use this for solid-color rects if you want)
    p = pack.alloc(1, 1)
    if not p:
        raise RuntimeError("atlas full")
    atlas.putpixel(p, (255, 255, 255, 255))
    white_uv = uv(p[0], p[1], 1, 1, atlas_w, atlas_h)

    # font metrics
    ascent, descent = font.getmetrics()
    line_gap = 0

    # ASCII glyphs
    for cp in range(32, 127):
        ch = chr(cp)
        bbox = font.getbbox(ch)
        if bbox is None:
            continue
        x0, y0, x1, y1 = bbox
        gw = max(1, x1 - x0)
        gh = max(1, y1 - y0)

        img = Image.new("L", (gw, gh), 0)
        d = ImageDraw.Draw(img)
        d.text((-x0, -y0), ch, font=font, fill=255)

        p = pack.alloc(gw, gh)
        if not p:
            raise RuntimeError("atlas full (glyphs)")
        gx, gy = p
        atlas.alpha_composite(Image.merge("RGBA", (img, img, img, img)), (gx, gy))

        u0, v0, u1, v1 = uv(gx, gy, gw, gh, atlas_w, atlas_h)
        adv = int(font.getlength(ch))
        glyphs.append({
            "codepoint": cp,
            "u0": u0, "v0": v0, "u1": u1, "v1": v1,
            "w": gw, "h": gh,
            "xoff": x0, "yoff": y0,
            "xadv": adv,
        })

    # icons
    icons_dir = Path("resources/gui/icons")
    if icons_dir.exists():
        for path in sorted(icons_dir.glob("*.png")):
            name = path.stem
            img = Image.open(path).convert("RGBA")
            iw, ih = img.size
            p = pack.alloc(iw, ih)
            if not p:
                raise RuntimeError("atlas full (icons)")
            ix, iy = p
            atlas.alpha_composite(img, (ix, iy))
            u0, v0, u1, v1 = uv(ix, iy, iw, ih, atlas_w, atlas_h)
            icons.append({
                "name": name,
                "id": fnv1a_32(f"spell.{name}".encode("utf-8")),
                "u0": u0, "v0": v0, "u1": u1, "v1": v1,
                "w": iw, "h": ih,
            })

    atlas_path = out_dir / "gui_atlas.png"
    atlas.save(atlas_path)

    # emit C header
    h_path = out_dir / "gui_atlas_meta.h"
    with h_path.open("w", newline="\n") as f:
        f.write("#pragma once\n")
        f.write("#include <core.h>\n\n")

        f.write("typedef struct guiops_atlas_region guiops_atlas_region;\n")
        f.write("struct guiops_atlas_region { u32 id; f32 u0, v0, u1, v1; i16 w, h; };\n\n")

        f.write("typedef struct guiops_glyph guiops_glyph;\n")
        f.write("struct guiops_glyph { u32 codepoint; f32 u0, v0, u1, v1; i16 w, h; i16 xoff, yoff; i16 xadv; };\n\n")

        f.write("typedef struct guiops_font guiops_font;\n")
        f.write("struct guiops_font { i16 ascent; i16 descent; i16 line_gap; i16 px; i16 _pad; u32 glyph_count; const guiops_glyph *glyphs; };\n\n")

        f.write(f"static const f32 guiops_white_uv[4] = {{ {white_uv[0]}f, {white_uv[1]}f, {white_uv[2]}f, {white_uv[3]}f }};\n\n")

        f.write(f"static const guiops_glyph guiops_glyphs_ascii[] = {{\n")
        for g in glyphs:
            f.write(f"{{ {g['codepoint']}u, {g['u0']}f, {g['v0']}f, {g['u1']}f, {g['v1']}f, {g['w']}, {g['h']}, {g['xoff']}, {g['yoff']}, {g['xadv']} }},\n")
        f.write("};\n\n")

        f.write(f"static const u32 guiops_glyph_count_ascii = {len(glyphs)}u;\n")
        f.write(f"static const guiops_font guiops_font_ascii = {{ {ascent}, {descent}, {line_gap}, {font_px}, 0, {len(glyphs)}u, guiops_glyphs_ascii }};\n\n")

        f.write("static const guiops_atlas_region guiops_icons[] = {\n")
        for ic in icons:
            f.write(f"{{ {ic['id']}u, {ic['u0']}f, {ic['v0']}f, {ic['u1']}f, {ic['v1']}f, {ic['w']}, {ic['h']} }},\n")
        f.write("};\n\n")

        f.write(f"static const u32 guiops_icon_count = {len(icons)}u;\n")

    print("wrote", atlas_path)
    print("wrote", h_path)

if __name__ == '__main__':
    main()
