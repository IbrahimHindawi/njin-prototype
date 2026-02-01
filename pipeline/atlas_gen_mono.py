from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
import math

def fnv1a_32(s: str) -> int:
    data = s.encode("utf-8")
    h = 2166136261
    for b in data:
        h ^= b
        h = (h * 16777619) & 0xffffffff
    return h

def uv_rect(x: int, y: int, w: int, h: int, aw: int, ah: int, flip_v: bool):
    u0 = x / aw
    u1 = (x + w) / aw
    if not flip_v:
        v0 = y / ah
        v1 = (y + h) / ah
    else:
        # OpenGL-friendly: (0,0) bottom-left in UV space
        v0 = 1.0 - ((y + h) / ah)
        v1 = 1.0 - (y / ah)
    return (u0, v0, u1, v1)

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

def render_glyph_cell(font: ImageFont.FreeTypeFont, ch: str, cell_w: int, cell_h: int, pad: int):
    # Draw into a fixed-size mono cell with consistent baseline.
    # We'll place the glyph using its bbox so it doesn't get clipped.
    bbox = font.getbbox(ch)
    if bbox is None:
        img = Image.new("L", (cell_w, cell_h), 0)
        return img

    x0, y0, x1, y1 = bbox
    gw = max(1, x1 - x0)
    gh = max(1, y1 - y0)

    img = Image.new("L", (cell_w, cell_h), 0)
    d = ImageDraw.Draw(img)

    # Center-ish horizontally, baseline-ish vertically.
    # Because it's monospace, this stays stable.
    # You can tweak these two lines if you want "tighter" packing later.
    dx = pad + (cell_w - 2 * pad - gw) // 2 - x0
    dy = pad + (cell_h - 2 * pad - gh) // 2 - y0

    d.text((dx, dy), ch, font=font, fill=255)
    return img

def main():
    # ---------- config ----------
    out_dir = Path("resources/gui")
    icons_dir = out_dir / "icons"
    font_path = Path("resources/fonts/JetBrainsMono-SemiBold.ttf")

    atlas_w = 1024
    atlas_h = 1024
    pad = 2
    font_px = 28          # tweak as you like
    flip_v = True         # if your textures appear upside-down, set False

    ascii_first = 32
    ascii_last = 126
    ascii_count = (ascii_last - ascii_first + 1)

    # ---------- load ----------
    out_dir.mkdir(parents=True, exist_ok=True)
    font = ImageFont.truetype(str(font_path), font_px)

    # Determine mono cell size (simple + safe):
    # use a couple of "wide" glyphs and add padding.
    sample = "MW@#0"
    max_w = 0
    max_h = 0
    for ch in sample:
        bbox = font.getbbox(ch)
        if bbox:
            x0, y0, x1, y1 = bbox
            max_w = max(max_w, x1 - x0)
            max_h = max(max_h, y1 - y0)

    cell_w = int(max_w + pad * 4)
    cell_h = int(max_h + pad * 4)

    # ---------- atlas ----------
    atlas = Image.new("RGBA", (atlas_w, atlas_h), (0, 0, 0, 0))
    pack = ShelfPacker(atlas_w, atlas_h, pad)

    # White pixel (handy for solid-color rects via UV)
    p = pack.alloc(1, 1)
    if not p:
        raise RuntimeError("atlas full (white pixel)")
    atlas.putpixel(p, (255, 255, 255, 255))
    white_uv = uv_rect(p[0], p[1], 1, 1, atlas_w, atlas_h, flip_v)

    # ASCII glyphs in fixed cells
    glyphs = []
    for cp in range(ascii_first, ascii_last + 1):
        ch = chr(cp)
        img_l = render_glyph_cell(font, ch, cell_w, cell_h, pad)

        p = pack.alloc(cell_w, cell_h)
        if not p:
            raise RuntimeError("atlas full (glyphs)")
        gx, gy = p

        rgba = Image.merge("RGBA", (img_l, img_l, img_l, img_l))
        atlas.alpha_composite(rgba, (gx, gy))

        u0, v0, u1, v1 = uv_rect(gx, gy, cell_w, cell_h, atlas_w, atlas_h, flip_v)
        glyphs.append((cp, u0, v0, u1, v1))

    # Icons (packed after glyphs)
    icons = []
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

            u0, v0, u1, v1 = uv_rect(ix, iy, iw, ih, atlas_w, atlas_h, flip_v)
            icons.append((name, fnv1a_32(f"spell.{name}"), u0, v0, u1, v1, iw, ih))

    # Write PNG
    atlas_png = out_dir / "gui_atlas.png"
    atlas.save(atlas_png)

    # Write C header
    meta_h = out_dir / "gui_atlas_meta.h"
    with meta_h.open("w", newline="\n") as f:
        f.write("#pragma once\n")
        f.write("#include <core.h>\n\n")

        f.write("typedef struct guiops_glyph_uv guiops_glyph_uv;\n")
        f.write("struct guiops_glyph_uv { f32 u0, v0, u1, v1; };\n\n")

        f.write("typedef struct guiops_atlas_region guiops_atlas_region;\n")
        f.write("struct guiops_atlas_region { u32 id; f32 u0, v0, u1, v1; i16 w, h; };\n\n")

        f.write(f"static const i16 guiops_font_cell_w = {cell_w};\n")
        f.write(f"static const i16 guiops_font_cell_h = {cell_h};\n")
        f.write(f"static const u32 guiops_ascii_first = {ascii_first}u;\n")
        f.write(f"static const u32 guiops_ascii_last = {ascii_last}u;\n")
        f.write(f"static const u32 guiops_glyph_count_ascii = {ascii_count}u;\n\n")

        f.write(f"static const f32 guiops_white_uv[4] = {{ {white_uv[0]}f, {white_uv[1]}f, {white_uv[2]}f, {white_uv[3]}f }};\n\n")

        f.write("static const guiops_glyph_uv guiops_glyphs_ascii[] = {\n")
        for (cp, u0, v0, u1, v1) in glyphs:
            f.write(f"{{ {u0}f, {v0}f, {u1}f, {v1}f }}, // {cp} '{chr(cp)}'\n")
        f.write("};\n\n")

        f.write("static inline guiops_glyph_uv guiops_glyph_uv_ascii(u32 codepoint) {\n")
        f.write("    if (codepoint < guiops_ascii_first || codepoint > guiops_ascii_last) {\n")
        f.write("        return (guiops_glyph_uv){0};\n")
        f.write("    }\n")
        f.write("    return guiops_glyphs_ascii[codepoint - guiops_ascii_first];\n")
        f.write("}\n\n")

        f.write("static const guiops_atlas_region guiops_icons[] = {\n")
        for (name, hid, u0, v0, u1, v1, iw, ih) in icons:
            f.write(f"{{ {hid}u, {u0}f, {v0}f, {u1}f, {v1}f, {iw}, {ih} }}, // spell.{name}\n")
        f.write("};\n\n")

        f.write(f"static const u32 guiops_icon_count = {len(icons)}u;\n")

    print("wrote", atlas_png)
    print("wrote", meta_h)
    print("cell", cell_w, cell_h, "glyphs", ascii_count, "icons", len(icons))
    print("flip_v", flip_v)

if __name__ == '__main__':
    main()
