"""Generate palette, font and game sprites as Riscplay-ready PNG assets."""
import re
import struct
import zlib
from pathlib import Path


COLORS = {
    "pixel_bg": (0, 0, 0),
    "pixel_white": (255, 255, 255),
    "pixel_green": (0, 255, 0),
    "pixel_red": (255, 48, 48),
    "pixel_yellow": (255, 255, 0),
    "pixel_cyan": (0, 255, 255),
    "pixel_magenta": (255, 0, 255),
    "pixel_gray": (128, 128, 128),
}

DIGITS = (0x7B6F, 0x2C97, 0x73E7, 0x73CF, 0x5BC9,
          0x79CF, 0x79EF, 0x7249, 0x7BEF, 0x7BCF)


def chunk(kind, data):
    body = kind + data
    return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))


def encode_png(width, height, rows):
    raw = b"".join(b"\0" + row for row in rows)
    header = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    return (
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", header)
        + chunk(b"IDAT", zlib.compress(raw))
        + chunk(b"IEND", b"")
    )


def save_mask(path, width, height, pixels, color):
    rows = []
    for y in range(height):
        row = bytearray()
        for x in range(width):
            row.extend((*color, 255) if pixels[y][x] else (0, 0, 0, 0))
        rows.append(bytes(row))
    path.write_bytes(encode_png(width, height, rows))


def scale_mask(pixels):
    source_height = len(pixels)
    source_width = len(pixels[0])
    width = (source_width * 3 + 1) // 2
    height = (source_height * 3 + 1) // 2
    return [
        [pixels[(y * 2) // 3][(x * 2) // 3] for x in range(width)]
        for y in range(height)
    ]


def save_game_mask(path, pixels, color):
    scaled = scale_mask(pixels)
    save_mask(path, len(scaled[0]), len(scaled), scaled, color)


def read_sprite_masks():
    source = (Path(__file__).resolve().parent / "sprites.h").read_text(encoding="utf-8")
    pattern = re.compile(
        r"SPR_(\w+)\s*=\s*\{\s*(\d+)\s*,\s*(\d+)\s*,\s*\{([^}]+)\}\s*\}"
    )
    sprites = {}
    for name, width, height, row_text in pattern.findall(source):
        masks = [int(value.strip(), 0) for value in row_text.split(",") if value.strip()]
        width, height = int(width), int(height)
        sprites[name] = [
            [bool(mask & (1 << (width - 1 - x))) for x in range(width)]
            for mask in masks[:height]
        ]
    required = {"ALIEN_A0", "ALIEN_A1", "ALIEN_B0", "ALIEN_B1",
                "ALIEN_C0", "ALIEN_C1", "SHIP", "BOOM"}
    if not required.issubset(sprites):
        raise ValueError("Não foi possível ler todos os sprites de sprites.h")
    return sprites


def write_assets():
    output = Path(__file__).resolve().parent / "assets"
    output.mkdir(exist_ok=True)

    for name, color in COLORS.items():
        save_mask(output / (name + ".png"), 1, 1, [[True]], color)
    save_mask(output / "pixel_strip.png", 127, 1,
              [[True] * 127], COLORS["pixel_white"])

    sprites = read_sprite_masks()
    sprite_colors = {
        "ALIEN_C0": ("magenta", COLORS["pixel_magenta"]),
        "ALIEN_C1": ("magenta", COLORS["pixel_magenta"]),
        "ALIEN_B0": ("cyan", COLORS["pixel_cyan"]),
        "ALIEN_B1": ("cyan", COLORS["pixel_cyan"]),
        "ALIEN_A0": ("yellow", COLORS["pixel_yellow"]),
        "ALIEN_A1": ("yellow", COLORS["pixel_yellow"]),
        "BOOM": ("white", COLORS["pixel_white"]),
    }
    for name, (suffix, color) in sprite_colors.items():
        mask = sprites[name]
        asset_name = "sprite_explosion_white" if name == "BOOM" else (
            "sprite_" + name.lower() + "_" + suffix
        )
        save_game_mask(output / (asset_name + ".png"), mask, color)

    ship = sprites["SHIP"]
    for suffix, color in (("green", COLORS["pixel_green"]),
                          ("red", COLORS["pixel_red"])):
        save_game_mask(output / ("sprite_ship_" + suffix + ".png"), ship, color)

    for color_name in ("white", "gray", "red"):
        color = COLORS["pixel_" + color_name]
        for digit, mask in enumerate(DIGITS):
            pixels = [
                [bool(mask & (1 << (14 - row * 3 - col))) for col in range(3)]
                for row in range(5)
            ]
            save_game_mask(output / ("digit_" + color_name + "_" + str(digit) + ".png"),
                           pixels, color)

    shield = []
    for y in range(10):
        row = []
        for x in range(22):
            solid = not (y < 3 and (x < 3 - y or x >= 22 - 3 + y))
            solid = solid and not (y >= 6 and 7 <= x < 15)
            row.append(solid)
        shield.append(row)
    save_game_mask(output / "shield_green.png", shield, COLORS["pixel_green"])

    save_game_mask(output / "player_bullet_white.png",
                   [[True] for _ in range(4)], COLORS["pixel_white"])
    save_game_mask(output / "alien_bullet_red.png",
                   [[True] for _ in range(4)], COLORS["pixel_red"])
    print("Gerados %d PNGs de jogo em %s" % (len(list(output.glob("*.png"))), output))


if __name__ == "__main__":
    write_assets()
