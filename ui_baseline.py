"""Drive the actual color cartridges. No browser, canned save files or patched ROMs."""
import argparse
import io
import os
import re
from pathlib import Path

from PIL import Image, ImageChops, PngImagePlugin
from pyboy import PyBoy
from games.src.card_pixels import CardPixels, NAVY

ROOT = Path(__file__).resolve().parent
SCREENS = ROOT / "games/src/screens"
FAILURES = ROOT / "test-results/flows"


class Game:
    def __init__(self, root, name, style):
        self.name = name
        self.tag = f"{name}-{style}"
        symbols = (root / "games" / (name + ".map")).read_text()
        self.sym = {k: int(a, 16) for a, k in re.findall(r"([0-9A-F]{8})  _(\w+)", symbols)}
        directory = "classic" if style == "classic" else "games"
        rom = root / directory / (name + ".gbc")
        self.cards = CardPixels(rom, self.sym["art"])
        self.gb = PyBoy(str(rom), window="null", sound_emulated=True)
        self.gb.set_emulation_speed(0)
        self.mem = self.gb.memory
        self.frames = {}
        self.scroll = []
        self.seeds = []
        self.event = None
        self.dealer = None
        self.cut_seed = 1
        self.chime_frames = []
        self.hook("chime", self.track_chime)
        self.hook("shuffle", self.shuffle)
        self.hook("celebrat", lambda: self.signal("final"))
        self.hook("key", lambda: self.signal("key"))
        self.hook("dialog", lambda: self.signal("dialog"))
        if name == "Euchre":
            self.hook("deal", self.set_dealer)
            self.hook("confirmB", lambda: self.signal("banner"))
        else:
            self.hook("discardP", lambda: self.seed(self.cut_seed))
            self.hook("twinkle", self.spotlight)

    def hook(self, name, callback):
        address = self.sym[name]
        self.gb.hook_register(address // 16384, address, lambda _: callback(), None)

    def signal(self, event):
        self.event = event
        if event == "dialog":
            self.actor = self.gb.register_file.A

    def track_chime(self):
        self.chime_frames.append((self.gb.register_file.A, self.read("note")))

    def spotlight(self):
        if self.gb.register_file.A == 0:
            self.signal("light")

    def seed(self, value):
        self.mem[self.sym["seed"]] = value & 255
        self.mem[self.sym["seed"] + 1] = value >> 8

    def shuffle(self):
        if self.seeds:
            self.seed(self.seeds.pop(0))

    def set_dealer(self):
        if self.dealer is not None:
            self.mem[self.sym["dealer"]] = self.dealer
            self.dealer = None

    def read(self, key, index=0):
        return self.mem[self.sym[key] + index]

    def values(self, key, length):
        start = self.sym[key]
        return list(self.mem[start:start + length])

    def row(self, y=16):
        address = 0x9800 + y * 32
        return bytes(self.mem[0, address:address + 20]).decode("latin-1")

    def save(self):
        state = io.BytesIO()
        self.gb.save_state(state)
        return state.getvalue()

    def restore(self, state):
        self.gb.load_state(io.BytesIO(state))
        self.event = None

    def tick(self, n=1):
        self.gb.tick(n, False)
        if n == 1:
            shake = self.mem[0xff42]
            self.scroll.append(shake)
            if self.read("impactAg") == 1:
                assert shake == 3, "thud without a major play"
            if shake:
                self.check_dust(shake)

    def check_dust(self, shake):
        # The OAM face must still be in flight when the board moves.
        y, x, tile = self.mem[0xfe00:0xfe03]
        assert 96 <= tile < 122 and 1 <= shake <= 3, (self.tag, tile, shake)
        frame = 3 - shake
        if shake == 3:
            self.contact = (x, y)
            assert self.read("impactAg") == 1, "thud missed the first bounce"
            assert self.mem[0xff26] & 12 == 12, "missing wave or noise channel"
            assert self.gb.sound.ndarray.max() > 0, "silent impact"
        else:
            assert ((x, y) == self.contact) == (shake == 1), (self.tag, x, y, shake)
        if self.name == "Euchre":
            assert self.contact in ((80, 80), (48, 78), (80, 48), (112, 78))
            row = 6 if self.contact[1] == 48 else 10
            addr = 0x9800 + 32*row + self.contact[0]//8 - 2
            assert [self.mem[0, a] for a in (addr, addr+3)] == [60+frame]*2
            assert [self.mem[1, a] for a in (addr, addr+3)] == [2, 34]
            top = 8*row - shake
            # The right tally must keep its own objects throughout the hit.
            if self.read("out") != 3:
                assert self.mem[0xfe50] == 64 and self.mem[0xfe54] == 72
            tile_addr = 0x9000 + 16*(60+frame)
        else:
            assert self.contact[1] == 80
            assert list(self.mem[0xfe18:0xfe20]) == [
                96-shake, x-8, frame, 2, 96-shake, x+16, frame, 34]
            top = self.mem[0xfe18] - 16
            tile_addr = 0x8000 + 16*frame
        plume = self.mem[0, tile_addr:tile_addr+16]
        assert any(plume)
        if frame == 0:
            # First visible dust must reach the card before its bottom edge.
            first = next(i//2 for i, bits in enumerate(plume) if bits)
            assert y-16+15 <= top+first <= y-16+20, (self.tag, y, top, first)

    def until(self, predicate, label, limit=800):
        for _ in range(limit):
            self.tick()
            if predicate():
                return
        raise AssertionError((self.tag, label, self.event, self.row(), self.row(14)))

    def check_impacts(self, count):
        # Track actual SCY writes during this play, including quiet cards.
        path = self.scroll
        for _ in range(count):
            while path and not path[0]:
                path = path[1:]
            assert path[:6] == [3, 0, 2, 0, 1, 0], (self.tag, path)
            path = path[6:]
        assert not any(path) and self.mem[0xff42] == 0, (self.tag, path)

    def press(self, button):
        self.scroll.clear()
        self.event = None
        self.gb.button(button, 4)

    def wait(self, expected=None):
        self.until(lambda: self.event is not None, expected)
        while self.event == "dialog":
            self.until(lambda: self.row()[18] == chr(220), "dialog caret", 120)
            self.tick(5)
            assert "PLAYS " not in self.row(), self.row()
            assert not self.mem[0xfe00], "unexpected reaction sprite over the table"
            if self.name == "Euchre":
                assert self.actor != 0 and "DISCARDS" not in self.row(), self.row()
            assert self.row()[4 if self.actor < 4 else 1] != " ", self.row()
            if self.name == "Euchre":
                if expected == "dialog":
                    break
            elif not any(note in self.row() for note in
                         ("TWO TO CRIB", "CUTS THE DECK", "LAST CARD")):
                break
            # Preserve the accumulated impact samples across action prompts.
            self.event = None
            self.gb.button("a", 4)
            self.until(lambda: self.event is not None, expected)
        if expected:
            assert self.event == expected, (expected, self.event, self.row())
        if self.event == "dialog":
            self.until(lambda: self.row()[18] == chr(220), "dialog caret", 120)
        elif self.event == "banner":
            self.until(lambda: self.mem[0xfe30] == (146 if self.read("panelCou") == 24 else 94) and self.mem[0xfe32] == 18, "banner caret", 35)
        else:
            self.tick(10)
        self.gb.tick(5, True)
        return self.event

    def step(self, button="a", expected="key"):
        self.press(button)
        return self.wait(expected)

    def snap(self, label):
        assert label not in self.frames, label
        self.frames[label] = self.gb.screen.image.convert("RGB")
        print(self.tag, label, flush=True)

    def compare(self, record):
        # A named 4-column contact sheet keeps every reference at native resolution.
        path = SCREENS / (self.tag + ".png")
        sheet = Image.new("RGB", (640, 144 * ((len(self.frames) + 3) // 4)))
        labels = list(self.frames)
        for i, frame in enumerate(self.frames.values()):
            sheet.paste(frame, (160 * (i % 4), 144 * (i // 4)))
        if record:
            SCREENS.mkdir(parents=True, exist_ok=True)
            meta = PngImagePlugin.PngInfo()
            meta.add_text("screens", "\n".join(labels))
            sheet.save(path, pnginfo=meta)
            return
        reference = Image.open(path)
        assert reference.info["screens"].splitlines() == labels, "Changed checkpoints"
        assert reference.size == sheet.size
        errors = []
        for i, (name, actual) in enumerate(self.frames.items()):
            x, y = 160 * (i % 4), 144 * (i // 4)
            expected = reference.crop((x, y, x + 160, y + 144))
            diff = ImageChops.difference(expected, actual)
            if diff.getbbox():
                errors.append((name, diff.getbbox()))
                out = FAILURES / self.tag / name
                out.mkdir(parents=True, exist_ok=True)
                for key, img in [("actual", actual), ("expected", expected), ("difference", diff)]:
                    img.save(out / (key + ".png"))
        assert not errors, (self.tag, errors, FAILURES)


def check_button(g, screen, button, column, label=None):
    # Compare the full 16x24 tile cell, including the inset on each side.
    # The counting screen scrolls four pixels to center its five cards.
    x = column * 8 - (4 if screen.startswith("summary-") else 0)
    reference = 8 if button == "A" else 72
    expected = g.frames["title"].crop((reference, 120, reference+16, 144))
    actual = g.frames[screen].crop((x, 120, x+16, 144))
    assert actual.tobytes() == expected.tobytes(), (screen, button, x)
    if label:
        assert g.row()[column+2:].replace("~", "Y").startswith(label), (screen, g.row())


def menus(g):
    g.tick(340)
    g.gb.tick(2, True)
    g.snap("title")
    check_button(g, "title", "A", 1, "START")
    check_button(g, "title", "B", 9, "SETTINGS")
    start = g.save()
    g.step("b")
    g.snap("settings")
    for expected in ([5, 7, 10] if g.name == "Euchre" else [1, 0]):
        g.step("right")
        assert g.read("goal" if g.name == "Euchre" else "byRank") == expected
    g.step("down")
    g.step("left")
    assert g.read("stick" if g.name == "Euchre" else "fastCard") == 1
    g.step("down")
    g.step("right")
    assert "SLOW" in g.row(9)
    g.step("down")
    for i in range(8):
        g.step("left")
        assert f"TYPE {8-i}" in g.row(11)
        if not i:
            g.snap("frame-eight")
    g.step("down")
    g.step()
    assert "HOW TO PLAY" in g.row(0)
    g.snap("help")
    check_button(g, "help", "B", 7, "BACK")
    g.step("b")
    assert g.read("menuRow") == 4
    g.step("down")
    g.snap("start-game")
    g.restore(start)
    return start


def finish_match(g):
    # Exercise the opposite outcome from the same final scoring prompt.
    before = g.save()
    for alternate in (True, False):
        if alternate:
            scores = [7, 10] if g.name == "Euchre" else [121, 106]
            for i, value in enumerate(scores):
                g.mem[g.sym["score"] + i] = value
        else:
            g.restore(before)
        g.chime_frames.clear()
        g.step("a", "final")
        winner = g.read("score") > g.read("score", 1)
        assert ("WIN!" if winner else "DEFEAT") in g.row(4), g.row(4)
        # Y is mirrored at tile 126 while the stripes use the font slot.
        assert g.row()[6:16].replace("~", "Y") == "PLAY AGAIN", g.row()
        assert bytes(g.mem[0, 0x97e0:0x97f0]) == bytes(g.mem[0, g.sym["art"]+89*16:g.sym["art"]+90*16])
        if g.name == "Cribbage":
            assert ("SKUNK" in g.row(11)) == (min(g.values("score", 2)) <= 90)
        g.snap("victory" if winner else "defeat")
        check_button(g, "victory" if winner else "defeat", "A", 4, "PLAY AGAIN")
        frame = g.frames["victory" if winner else "defeat"]
        assert frame.crop((64, 0, 96, 24)).getcolors() == [(32*24, NAVY)]
        # The rim tiles must not reintroduce floorboards at the corners.
        assert all(frame.getpixel((x, y)) == NAVY
                   for x in (0, 1, 158, 159) for y in range(24))
        # Check both the animation and its clear central lane. OAM X
        # includes the eight-pixel hardware offset.
        assert all(x < 32 or x > 136 for x in g.mem[0xfe01:0xfe60:4])
        particles = list(g.mem[0xfe00:0xfe60:4])
        assert g.gb.sound.ndarray.max() > 0, "silent result"
        g.tick(65)
        durations = [6,6,8,5,25] if winner else [8,8,8,9,27]
        expected = [(winner, i) for i,d in enumerate(durations) for _ in range(d)]
        assert g.chime_frames[:len(expected)] == expected
        assert g.read("note") == 5 and g.gb.sound.ndarray.max() == 0
        assert all(g.mem[0xfe00+4*i] != y for i, y in enumerate(particles))
        assert g.row()[6:16].replace("~", "Y") == "PLAY AGAIN"


def replay(g):
    g.step()
    assert g.frames["title"].tobytes() == g.gb.screen.image.convert("RGB").tobytes()
    g.step("start", None)
    assert g.values("score", 2) == [0, 0]


def headline(g):
    return bytes(g.values("headline", 26)).split(b"\0")[0].decode()


def check_hand(g, mask, selected):
    # Slot colors must agree with legality. The cursor changes ink, never height.
    count = g.read("size") if g.name == "Euchre" else g.read("remainin")
    frame = g.gb.screen.image.convert("RGB")
    if g.name == "Euchre":
        hand = g.values("h", count)
    else:
        hand = [c for j, c in enumerate(g.values("h", 4)) if not g.read("used") & (1 << j)]
    assert len(hand) == count
    for i in range(count):
        x = 10 - count + i * 2
        addr = 0x9800 + 32 * 12 + x
        ink = g.mem[1, addr]
        assert ink in ((5,) if i == selected else (2, 3) if mask & (1 << i) else (1,))
        assert 96 <= g.mem[0, addr] < 122
        assert g.mem[0, addr + 64] == (38 if i == selected else 36 if mask & (1 << i) else 40)
        state = "selected" if i == selected else "normal" if mask & (1 << i) else "disabled"
        g.cards.check(frame, x*8, 96, hand[i], state, f"hand-{i}")


def check_dealer_prompt(g):
    frame = g.gb.screen.image.convert("RGB")
    assert g.read("size") == 6 and "DISCARD" in g.row()
    assert frame.crop((48, 72, 112, 96)).getcolors() == [(1536, (16, 96, 96))]
    return frame.crop((0, 120, 160, 144)).tobytes()


def check_discard(g, label, selected):
    frame = g.frames[label]
    # A 20px deck is centered between the rails at y=32 and y=112.
    g.cards.check(frame, 72, 62, 52, "normal", f"{label}-deck")
    for i, card in enumerate(g.values("h", 6)):
        x = 32 + 16*i
        y = 96 - 8*g.read("raised", i)
        state = "selected" if i == selected else "normal"
        g.cards.check(frame, x, y, card, state, f"{label}-{i}")
        g.cards.check(frame, x, 32, 52, "normal", f"{label}-back-{i}")


def check_badges(frame, trump=None, *, seats_visible=False):
    def pixels(x, y, w, h):
        return {frame.getpixel((x+i, y+j)) for i in range(w) for j in range(h)}

    blue, red, gold = (80, 176, 248), (240, 48, 80), (248, 192, 64)
    portraits = [(8, blue), (136, red)]
    if trump is not None:
        portraits += [(24, blue), (120, red)]
    for x, color in portraits:
        assert pixels(x, 2, 16, 16) & {blue, red} == {color}
        # Center each 13-pixel portrait between the two trim lines.
        rows = [y for y in range(20) if color in pixels(x, y, 16, 1)]
        assert (min(rows), max(rows)) == (3, 15)
        assert pixels(x, 1, 16, 1) == pixels(x, 17, 16, 1) == {(248, 240, 208)}
    # Each end cap mirrors the upper trim. These tiles sit beside
    # the animated ribbon in VRAM, so check them while it is moving.
    for x in (7, 152):
        for y in range(4):
            assert frame.getpixel((x,y)) == frame.getpixel((x,18-y))
    if trump is None:
        assert pixels(72, 8, 16, 16) & {blue, red} == {red}
        return

    # The outer two pixels of floor remain clear beside each chair.
    if seats_visible:
        for x in (0, 1, 158, 159):
            assert (24, 32, 72) not in pixels(x, 64, 1, 16)
        # The 20-pixel card face and the seated players share line 72.
        for x in (40, 104):
            assert pixels(x+2, 63, 11, 1) == pixels(x+2, 80, 11, 1) == {(248, 240, 208)}
            assert pixels(x+1, 62, 1, 20) == {NAVY}
    # Check both corners in the rendered frame, including during a banner.
    def rim(left):
        return {(x,y) for x in range(15) for y in range(13)
                if frame.getpixel((left+x,104+y)) == gold}

    assert len(rim(4)) == 36 and rim(4) == rim(141)
    white, scarlet = (248, 240, 208), (240, 48, 72)
    assert pixels(8, 107, 7, 7) & {white, scarlet} == {white if trump < 2 else scarlet}


def opening(g):
    g.press("a")
    g.until(lambda: g.mem[0xff4a] == 0 and g.mem[0xff40] & 32 and
            not g.mem[0xff40] & 8 and g.mem[0xff4b] == 7, "team introduction")
    g.gb.tick(15, True)
    g.snap("matchup")


def euchre(g, start):
    # Deal 28 lets every CPU pass both rounds, so we can replay each bidding path.
    g.dealer, g.seeds = 0, [28]
    opening(g)
    rise = []
    for frame in range(700):
        g.tick()
        assert not (g.mem[0xfe02] == 69 and g.mem[0xfe00])
        if g.mem[0xff40]&32 and g.mem[0xff4a] >= 120:
            rise.append(g.mem[0xff4a])
        if "ETHAN PASSES" in g.row():
            break
    assert len(set(rise)) >= 17 and rise == sorted(rise,reverse=True)
    g.gb.tick(8, True)
    g.snap("pass")
    early = g.save()
    g.press("a")
    g.until(lambda: not g.mem[0xff40]&32, "immediate dismissal", 8)
    g.until(lambda: "KRIS PASSES" in g.row(), "next player", 110)
    g.restore(early)
    g.press("b")
    g.tick(220)
    assert not g.mem[0xfe00] and "ETHAN PASSES" in g.row()
    assert [g.mem[0,0x9c01+i] for i in (0,32,64,1,33,65)] == list(range(230,236))
    assert "ETHAN PASSES" in g.row()
    g.press("a")
    g.wait("key")
    assert g.read("up") == 8 and g.read("dealer") == 0
    g.snap("bid")
    assert g.row()[3:6] == "".join(map(chr, range(228, 231)))
    check_button(g, "bid", "A", 7)
    check_button(g, "bid", "B", 1)
    frame = g.frames["bid"]
    # Side backrests flank the players. Floorboards remain visible outside.
    for y in range(64, 80):
        for x in range(7):
            assert frame.getpixel((x,y)) == frame.getpixel((159-x,y))
    assert frame.getpixel((2,70)) == NAVY and frame.getpixel((1,70)) != NAVY
    # The hint uses the same seams as the surrounding strip.
    for y in (121, 122, 141):
        for x in range(128, 152):
            assert frame.getpixel((x,y)) == frame.getpixel((120,y))
    assert [y for y in range(120,144) if any(
        frame.getpixel((x,y)) in ((248,192,64),(248,240,208)) for x in range(128,152)
    )] == [*range(126,131), *range(133,138)]
    check_hand(g, 31, None)
    g.cards.check(g.frames["bid"], 72, 40, g.read("up"), "normal", "upcard")
    bid = g.save()
    g.event = None
    g.gb.button("a",310)
    g.tick(182)
    g.gb.tick(3, True)
    assert "SOLO  3/5S" in g.row() and g.read("out") == 4
    g.snap("solo-hold")
    check_button(g, "solo-hold", "A", 4, "SOLO")
    g.tick(109)
    assert g.read("out") == 4
    g.wait("banner")
    assert g.read("out") == 2 and headline(g) == "RED ORDERS UP SOLO"
    g.snap("solo-call")
    g.restore(bid)
    g.step("b")
    assert "CALL" in g.row() and g.read("secondBi")
    g.snap("round-two")
    check_button(g, "round-two", "A", 7, "CALL")
    check_button(g, "round-two", "B", 1)
    g.step()
    assert "TRUMP" in g.row() and [ord(g.row()[i]) for i in (10, 13, 16)] == [93, 94, 95]
    g.snap("suit-picker")
    g.step("b")
    g.step()
    g.step("right")
    g.step("a", "banner")
    assert g.read("tr") == 2 and headline(g) == "RED CALLS TRUMP"
    assert not g.mem[0xfe00], "local caller should have no exclamation"
    g.snap("second-call")
    check_badges(g.frames["second-call"], g.read("tr"))
    g.restore(bid)
    g.step("b")
    g.step("b", "dialog")
    assert "ALL PASSED" in g.row()
    g.snap("all-pass")
    g.press("a")
    g.until(lambda: g.read("dealer") == 1, "dealer rotation")
    assert g.values("score", 2) == [0, 0]
    g.restore(start)
    g.step("b")
    for button in ("down", "right", "up", "up"):
        g.step(button)
    g.dealer, g.seeds = 0, [28]
    g.step()
    g.step("b")
    assert "CALL" in g.row() and g.row()[3:6] != "".join(map(chr, range(228, 231)))
    g.snap("stick-dealer")
    g.press("b")
    g.tick(50)
    assert "CALL" in g.row() and g.read("maker") == 4
    g.step()
    assert "TRUMP" in g.row()
    # A partner calling alone leaves the user to discard, then spectate.
    g.restore(start)
    g.dealer, g.seeds = 0, [84]
    g.step("a", "banner")
    assert headline(g) == "KRIS ORDERS UP SOLO" and g.read("out") == 0
    assert not g.mem[0xfe00], "unexpected reaction over caller"
    g.snap("partner-solo")
    g.step()
    check_dealer_prompt(g)
    g.step("a", "banner")
    assert g.read("size") == 5 and "WINS TRICK" in headline(g)
    g.snap("sitting-out")
    # Start the five-trick fixture at match point.
    g.restore(bid)
    g.mem[g.sym["score"]] = 9
    g.step("a", "banner")
    assert headline(g) == "RED ORDERS UP"
    g.snap("order-up")
    g.gb.button("b", 4)
    g.tick(64)
    assert g.read("size") == 5 and g.read("ribbonX") == 7
    g.step()
    prompt = check_dealer_prompt(g)
    g.snap("dealer-pickup")
    check_hand(g, 63, 0)
    g.step("right")
    check_hand(g, 63, 1)
    assert check_dealer_prompt(g) == prompt
    g.step("left")
    check_hand(g, 63, 0)
    assert check_dealer_prompt(g) == prompt
    g.step()
    assert g.read("choices") == 3 and g.read("size") == 5
    check_hand(g, 3, 0)
    # West leads with the left bower, north trails, east overtakes with the right.
    g.check_impacts(2)
    g.snap("follow-suit")
    for p, x, y in [(1, 40, 62), (2, 72, 32), (3, 104, 62)]:
        g.cards.check(g.frames["follow-suit"], x, y, g.read("played", p), "normal", f"table-{p}")
    check_badges(g.frames["follow-suit"], g.read("tr"), seats_visible=True)
    for slot in (24, 32):
        assert [g.mem[0xfe00 + 4*(slot+j)] - 16 for j in range(4)] == [64, 64, 72, 72]
    g.step("left")
    check_hand(g, 3, 1)
    g.snap("wrap-legal")
    g.step("right")
    check_hand(g, 3, 0)
    for trick, who in enumerate(["SILVER", "RED", "ETHAN", "RED", "RED"]):
        if trick:
            g.step()
        g.press("a")
        if not trick:
            # South plays last here. Check the settled card before capture.
            g.until(lambda: 96 <= g.mem[0, 0x9800 + 8*32 + 9] < 122 and not g.mem[0xfe00],
                    "south landing")
            g.gb.tick(3, True)
            g.cards.check(g.gb.screen.image, 72, 64, g.read("played"), "normal", "south")
        g.wait("banner")
        if trick < 2:
            g.check_impacts(trick)  # South trails on the first trick and wins the next.
        assert headline(g) == who + " WINS TRICK"
        assert sum(g.values("taken", 4)) == trick and g.read("size") == 4 - trick
        g.cards.check(g.gb.screen.image, 96, 58, g.read("heldCard"), "normal", f"winner-{trick}")
        if trick < 3:
            g.snap("trick-" + who.lower())
    g.step("a", "banner")
    assert headline(g) == "RED + KRIS MADE IT" and g.values("score", 2) == [10, 0]
    # The last trick is gone before the next hand is exposed. Only the
    # confirmation caret can float above the full-height result window.
    assert g.mem[0xff4a] == 0 and g.mem[0xff4b] == 7
    assert [i for i in range(40) if g.mem[0xfe00+4*i]] == [12]
    assert bytes(g.mem[0,0x9da4:0x9db0]) == b"3  TRICKS  2"
    g.snap("hand-result")
    # A complete set of ribbons has reused the top three tiles of A.
    # Continue the same game into a CPU dealer pickup before testing victory.
    finished = g.save()
    g.mem[g.sym["score"]] = 4
    g.seeds = [28]
    g.step()
    g.snap("next-bid")
    check_button(g, "next-bid", "A", 7)
    check_button(g, "next-bid", "B", 1)
    assert g.read("dealer") == 1
    g.step("a", "banner")
    g.step()
    assert g.values("size", 4) == [5, 5, 4, 4]
    g.restore(finished)
    finish_match(g)
    g.seeds, g.dealer = [28], 0
    replay(g)


def check_crib_badge(g, visible):
    # The review header scrolls by four pixels. Check the actual gold rim.
    pixels = g.gb.screen.image.load()
    gold = [(x, y) for y in range(28, 40) for x in range(160)
            if pixels[x, y][:3] == (248, 192, 64)]
    if visible:
        assert gold and min(x for x, y in gold) == 62 and max(x for x, y in gold) == 97
        assert g.row(4)[8:13] == "".join(map(chr, range(27, 32)))
    else:
        assert not gold


def cribbage(g, start):
    # Repeat a tie, then let the CPU deal. The second seed also fixes the starter.
    g.seeds = [4, 1, 2, 2]
    opening(g)
    g.wait("dialog")
    assert "TIE! CUT AGAIN." in g.row()
    g.snap("low-cut-tie")
    g.step("a", "dialog")
    assert "CPU DEALS." in g.row()
    g.snap("low-cut")
    cut = g.save()
    g.step()
    assert "DISCARD 2" in g.row()
    g.snap("discard")
    check_discard(g, "discard", 0)
    g.step()
    g.snap("raised")
    check_discard(g, "raised", 0)
    g.step("right")
    g.step()
    assert "CONFIRM" in g.row()
    g.snap("confirm")
    check_discard(g, "confirm", None)
    check_badges(g.frames["confirm"])
    g.step("b")
    g.step()
    assert g.values("raised", 6) == [1, 0, 0, 0, 0, 0]
    g.step()
    g.step("up")
    g.step("down")
    assert g.row()[6] == chr(220)
    confirm = g.save()
    g.step()
    assert g.read("starter") == 22 and g.read("cribDown")
    check_hand(g, 15, 0)
    g.snap("peg-start")
    g.cards.check(g.frames["peg-start"], 120, 32, g.read("starter"), "normal", "starter")
    for message, total, points, name in [
            ("Fifteen!", 15, 2, "fifteen"), ("You call go!", 27, 2, "go"),
            ("Pair!", 14, 5, "pair"), ("Last", 30, 6, "last")]:
        g.step("a", "dialog")
        g.check_impacts(int(name in ("fifteen", "pair")))
        assert message.upper() in g.row() and g.read("total") == total
        assert g.values("score", 2) == [0, points]
        g.snap(name)
        if name == "last":
            break
        g.step()
        if name == "go":
            assert g.read("total") == 0 and g.values("piled", 2) == [1, 1]
            g.snap("both-piles")
    for page, (labels, total, score) in enumerate([
            (["No matches"], 0, 0),
            (["Fifteen!", "Fifteen!", "Run!"], 9, 15),
            (["Fifteen!"] * 4 + ["Pair!"], 10, 25)]):
        for index, label in enumerate(labels):
            g.step("a" if not index else "right", "light")
            assert label in g.row(14) and g.read("showPage") == page
            check_crib_badge(g, page == 2)
            assert g.row().index(chr(91)) == (20 - len(labels)) // 2 + index
            if not index or index + 1 == len(labels):
                g.snap(f"count-{page}-{index}")
        g.tick(140)
        assert "New score" not in g.row(14)
        g.step()
        assert "New score" in g.row(14) and int(g.row(14)[14:17]) == score
        assert int(g.row(12)[14:17]) == total
        check_crib_badge(g, page == 2)
        g.snap(f"summary-{page}")
        check_button(g, f"summary-{page}", "A", 18)
    scores = g.values("score", 2)
    g.step("left", "light")
    assert "Pair!" in g.row(14)
    g.step("right")
    assert scores == g.values("score", 2)
    g.snap("review-return")
    g.step()
    assert "DISCARD 2" in g.row() and g.read("dealer") == 0
    g.snap("next-deal")
    # An 8, 10 and king leave just three points. The 4 must be dim and
    # cannot be selected, even though its slot is next to the legal 3.
    g.restore(cut)
    g.seeds = [1440]
    for button in ("a", "a", "right", "a", "a", "a"):
        g.step(button)
    assert g.read("total") == 18
    g.step("a", "dialog")
    assert "CPU CALLS GO!" in g.row() and g.read("total") == 28
    g.snap("cpu-go")
    g.step()
    check_hand(g, 1, 0)
    g.step("right")
    check_hand(g, 1, 0)
    g.snap("only-legal")
    g.step("a", "dialog")
    assert "31!" in g.row() and g.values("score", 2) == [2, 0]
    g.check_impacts(1)
    g.snap("thirty-one")
    g.step()
    assert g.read("total") == 10 and g.values("score", 2) == [2, 0]
    # At match point, heels must finish play before pegging or a second count.
    g.restore(confirm)
    g.cut_seed = 7
    g.mem[g.sym["score"] + 1] = 120
    g.step("a", "dialog")
    assert "HEELS" in g.row() and g.read("score", 1) == 121
    g.snap("heels")
    finish_match(g)
    g.seeds = [2]
    replay(g)
    assert "YOU DEAL." in g.row()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("game", choices=["Euchre", "Cribbage"])
    parser.add_argument("style", choices=["types", "classic"])
    parser.add_argument("--rom-root", type=Path, default=ROOT)
    parser.add_argument("--record", action="store_true")
    args = parser.parse_args()
    if args.record and os.environ.get("CI"):
        parser.error("CI cannot update reference images")
    g = Game(args.rom_root, args.game, args.style)
    try:
        start = menus(g)
        (euchre if args.game == "Euchre" else cribbage)(g, start)
        g.compare(args.record)
        print(g.tag, len(g.frames), "checkpoints", "recorded" if args.record else "passed")
    except Exception:
        FAILURES.mkdir(parents=True, exist_ok=True)
        g.gb.tick(1, True)
        g.gb.screen.image.save(FAILURES / (g.tag + "-last.png"))
        raise
    finally:
        g.gb.stop(False)


if __name__ == "__main__":
    main()
