"""Independent checks for the standard 13x20 card and its offset shadow."""
from pathlib import Path

NAVY = (24, 32, 72)
IVORY = (248, 240, 208)
GOLD = (248, 208, 64)
GREY = (112, 144, 136)
RED = (208, 32, 64)
OUT = Path(__file__).resolve().parents[2] / "test-results/flows/cards"


def shape(x, y):
    # The cast shadow extends one pixel down and right. The two opposite
    # corners and the padding around the card must remain transparent.
    if 2 <= x <= 12 and 1 <= y <= 18:
        return "face"
    if (1 <= x <= 13 and y < 20) or (2 <= x <= 14 and 1 <= y <= 20):
        return "edge"
    return "outside"


class CardPixels:
    def __init__(self, rom, art):
        self.name = Path(rom).stem
        self.style = "classic" if Path(rom).parent.name == "classic" else "types"
        data = Path(rom).read_bytes()[art:art + 144*16]
        self.cards = {}
        for card in range(53):
            rank, suit = 96 + 2*(card % 13), 122 + 4*(card // 13)
            tiles = list(range(138, 144)) if card == 52 else [
                rank, rank+1, suit, suit+1, suit+2, suit+3]
            pixels = []
            for y in range(24):
                for x in range(16):
                    tile = tiles[2*(y//8) + x//8]
                    row = 16*tile + 2*(y%8)
                    v = sum(((data[row+b] >> (7-x%8)) & 1) << b for b in (0, 1))
                    region = shape(x, y)
                    if region == "outside":
                        allowed = (0,)
                    elif region == "edge":
                        allowed = (3,)
                    elif card == 52:
                        allowed = (1, 2, 3)
                    elif 4 <= x <= 10 and (2 <= y <= 7 or 9 <= y <= 15):
                        allowed = (1, 2)
                    else:
                        allowed = (2,)
                    assert v in allowed, (rom, card, x, y, region, v, allowed)
                    if v:
                        pixels.append((x, y, v))
            self.cards[card] = pixels

    def check(self, image, x, y, card, state, label):
        """Compare every visible pixel, independent of recorded PNG references."""
        ink = RED if card >= 26 else NAVY
        if state == "selected" and card >= 26:
            ink = (176, 8, 40)
        elif state == "disabled":
            ink = NAVY
        fill = {"normal": IVORY, "selected": GOLD, "disabled": GREY}[state]
        palette = (None, ink, fill, NAVY)
        pixels = image.load()
        for dx, dy, index in self.cards[card]:
            actual = pixels[x+dx, y+dy][:3]
            if actual != palette[index]:
                OUT.mkdir(parents=True, exist_ok=True)
                image.save(OUT / f"{self.name}-{self.style}-{label}.png")
                raise AssertionError(
                    f"{self.name} {self.style} {label} {state} card {card} "
                    f"{shape(dx, dy)} at ({x+dx}, {y+dy}) "
                    f"expected {palette[index]}, got {actual}")

    def check_flight(self, gb, frame, sprites):
        # The six top-priority sprites carry a complete card. Flips,
        # shrinking stacks and the small title fan have their own shapes.
        m = sprites
        y, x, tile = m[:3]
        if not y or not (96 <= tile < 122 or tile == 138):
            return False
        if tile == 138:
            card = 52
        else:
            suit = (m[10] - 122) // 4
            assert 0 <= suit < 4, (frame, tile, suit)
            card = (tile-96)//2 + 13*suit
        self.check(gb.screen.image, x-8, y-16, card, "normal", f"flight-{frame}")
        return True
