"""Shared artwork for the table, score plaques and fullscreen portraits."""
def counter():
    # Object colours are transparent, navy, gold and the digit or suit ink.
    pixels = [[0] * 16 for _ in range(16)]
    for y, inset in enumerate((4, 2, 1, 1, 0, 0, 0, 0, 0, 1, 1, 2, 4)):
        for x in range(inset, 15 - inset):
            pixels[y][x] = 2 if y in (0, 12) or x in (inset, 14 - inset) else 1
    return pixels


def portrait(heads, person):
    """Read the same 16-by-11 portrait for both sizes of a player badge."""
    rows = []
    for y in range(11):
        row = []
        for x in range(16):
            n = 64*person + 32*(y//8) + 16*(x//8) + 2*(y%8)
            value = sum(((heads[n+j] >> (7-x%8)) & 1) << j for j in (0, 1))
            if not person and y < 5 and 4 <= x <= 11:
                cap = ('.######.', '##....##', '#..##..#', '########', '########')
                value = 2 if cap[y][x-4] == '#' else 1
            if y == 10 and not 4 <= x <= 11:
                value = 0
            row.append(value)
        rows.append(row)
    return rows


def outline(image):
    """Add a one-pixel team-colour keyline to a transparent silhouette."""
    w, h = len(image[0]), len(image)
    result = [row[:] for row in image]
    for y, row in enumerate(image):
        for x, pixel in enumerate(row):
            if not pixel and any(0 <= u < w and 0 <= v < h and image[v][u]
                                 for u,v in ((x-1,y),(x+1,y),(x,y-1),(x,y+1))):
                result[y][x] = 2
    return result
