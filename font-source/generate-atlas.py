#!/usr/bin/env python3
import sys, struct
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageOps
MAGIC = b"\xfftfm"
HEADER = struct.Struct("<4s6I")
RECORD = struct.Struct("<HBBbbbBhh")
SIZE = 512
STROKE = 2
CONTROL_GLYPHS = {1:"O",2:"U",3:"Y",4:"A",5:"←",6:"→",7:" ",8:" "}

def read_tfm(path):
    raw = path.read_bytes()
    magic, endian, width, height, asc, desc, count = HEADER.unpack_from(raw)
    if magic != MAGIC or endian != 0x12345678:
        raise ValueError("Unexpected TFM header or byte order")
    if count > 256 or len(raw) < HEADER.size + count * RECORD.size:
        raise ValueError("Inconsistent TFM record count")
    records = [RECORD.unpack_from(raw, HEADER.size + i * RECORD.size)
               for i in range(count)]
    if len({r[0] for r in records}) != count:
        raise ValueError("Duplicate glyph IDs")
    return (width, height, asc, desc), {r[0]: r for r in records}


def make_tiles(font, codepoints):
    tiles = {}
    for cp in codepoints:
        # Independent DejaVu letters/arrows preserve the known legacy IDs.
        # Unreferenced IDs 7 and 8 retain neutral blank slots.
        char = chr(cp) if 32 <= cp <= 126 else CONTROL_GLYPHS[cp]
        advance = max(1, round(font.getlength(char)))
        l, t, r, b = font.getbbox(char, anchor="ls", stroke_width=STROKE)
        w, h = max(1, r-l), max(1, b-t)
        if char == " ":
            l, t, r, b = 0, 0, 1, 1
            w, h = 1, 1
        if not (-128 <= l <= 127 and -128 <= -b <= 127 and
                0 < advance <= 127 and w <= 255 and h <= 255):
            raise ValueError("Glyph metrics exceed TFM field limits")
        images = {}
        for key, fill in (("white", (255,255,255,255)),
                          ("red", (224,30,38,255)),
                          ("outline", (255,222,30,255))):
            im = Image.new("RGBA", (w,h))
            if char != " ":
                ImageDraw.Draw(im).text((-l,-t), char, font=font,
                     anchor="ls", fill=fill,
                     stroke_width=STROKE if key == "outline" else 0,
                     stroke_fill=(0,0,0,255))
            images[key] = im
        tiles[cp] = (w,h,l,-b,advance,images)
    return tiles


def pack_tiles(tiles):
    # Independent shelf packing, with transparent guard bands.
    x = y = 3
    shelf = 0
    positions = {}
    for cp in sorted(tiles, key=lambda c: (-tiles[c][1], -tiles[c][0], c)):
        w,h,*_ = tiles[cp]
        if x+w+3 > SIZE:
            x, y, shelf = 3, y+shelf+5, 0
        if y+h+3 > SIZE:
            return None
        positions[cp] = x,y
        x += w+5
        shelf = max(shelf,h)
    return positions


def generate(out, font_path, codepoints, orientation):
    for size in (56,54,52,50,48,46,44):
        font = ImageFont.truetype(str(font_path), size)
        tiles = make_tiles(font, codepoints)
        positions = pack_tiles(tiles)
        if positions is not None:
            break
    else:
        raise ValueError("Could not pack font glyphs")
    asc, desc = font.getmetrics()
    asc += STROKE
    desc += STROKE
    atlases = {k: Image.new("RGBA",(SIZE,SIZE)) for k in ("white","red","outline")}
    records = []
    for cp in sorted(tiles):
        w,h,l,yo,advance,images = tiles[cp]
        x,top = positions[cp]
        if orientation == "bottom-up":
            ypos = SIZE-top-h
            paste_top = top
        else:
            ypos = top
            paste_top = top
        for k, im in images.items():
            atlases[k].paste(im if orientation == "bottom-up" else ImageOps.flip(im),
                             (x,paste_top))
        records.append((cp,w,h,l,yo,advance,0,x,ypos))
    out.mkdir(parents=True, exist_ok=True)
    tfm_path = out/"dejavu.tfm"
    tfm_path.write_bytes(HEADER.pack(MAGIC,0x12345678,SIZE,SIZE,asc,desc,len(records))
                         + b"".join(RECORD.pack(*r) for r in records))
    for k, im in atlases.items():
        im.save(out/f"dejavu_{k}.png")
    meta, parsed = read_tfm(tfm_path)
    assert meta == (SIZE,SIZE,asc,desc)
    assert set(parsed) == set(codepoints)
    assert tfm_path.stat().st_size == HEADER.size+len(records)*RECORD.size
    for cp,r in parsed.items():
        _,w,h,_,_,advance,_,x,ypos = r
        assert x >= 0 and ypos >= 0 and x+w+2 < SIZE and ypos+h+2 < SIZE
        assert advance > 0
        if 33 <= cp <= 126 or cp in range(1, 7):
            top = SIZE-ypos-h if orientation == "bottom-up" else ypos
            assert atlases["white"].getchannel("A").crop((x,top,x+w,top+h)).getbbox()
    print(f"New atlas: {SIZE}x{SIZE}, font size {size}, {len(records)} records")
    print("TFM length, glyph bounds, printable coverage and atlas dimensions: PASS")
    return meta, parsed, size



if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: generate-atlas.py FONT.ttf OUTPUT_DIRECTORY")
    generate(Path(sys.argv[2]), Path(sys.argv[1]),
             list(range(1,9)) + list(range(32,127)), "bottom-up")
