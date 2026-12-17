"""Shared release identifiers for the GBA header, title and build tools."""

VERSION = "0.9.1"
ROM_NAME = f"SimFarm-{VERSION}.gba"
ROM_HEADER = f"SIMFARM{VERSION}".encode("ascii").ljust(12, b"\0") + b"BSF600\x96"

if len(ROM_HEADER) != 19:
    raise ValueError("The GBA title field is limited to 12 bytes.")


def stamp_version(image, palette):
    """Draw the small lower-left label in the already indexed title image."""
    glyphs = {
        "V": (5, 5, 5, 5, 2), " ": (0, 0, 0, 0, 0), ".": (0, 0, 0, 0, 1),
        "0": (7, 5, 5, 5, 7), "1": (2, 6, 2, 2, 7), "2": (7, 1, 7, 4, 7),
        "3": (7, 1, 7, 1, 7), "4": (5, 5, 7, 1, 1), "5": (7, 4, 7, 1, 7),
        "6": (7, 4, 7, 5, 7), "7": (7, 1, 1, 2, 2), "8": (7, 5, 7, 5, 7),
        "9": (7, 5, 7, 1, 7),
    }
    x, y = 2, image.height - 6
    pixels = []
    for ch in f"V {VERSION}":
        width = 1 if ch in ". " else 3
        for j, bits in enumerate(glyphs[ch]):
            for i in range(width):
                if bits & (1 << (width - 1 - i)):
                    pixels.append((x + i, y + j))
        x += width + 1
    # The label crosses from the black margin onto the light wooden frame.
    for offset, color in ((1, 0), (0, 0x7fff)):
        index = palette.index(color)
        for x, y in pixels:
            if palette[image.getpixel((x + offset, y + offset))] != color:
                image.putpixel((x + offset, y + offset), index)
