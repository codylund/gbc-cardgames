"""Verify direct play and settings, action motion and matchup portraits."""
from pathlib import Path
import re
from pyboy import PyBoy
from card_pixels import CardPixels


def verify(game, directory, settings):
    crib = game == "Cribbage"
    sym = {n: int(a, 16) for a, n in re.findall(
        r'([0-9A-F]{8})  _(\w+)', Path(game+'.map').read_text())}
    rom = Path(directory)/(game+'.gbc')
    cards = CardPixels(rom, sym["art"])
    heads = rom.read_bytes()[sym['stageHea' if crib else 'teamHead']:]
    g = PyBoy(str(rom), window='null', sound_emulated=False)
    g.set_emulation_speed(0)
    m = g.memory
    g.tick(340, False)
    if settings:
        for k in ['b', 'up']:
            g.button(k, 4)
            g.tick(70, False)
    g.button('a', 4)
    entrance, exit_path, stripes = [], [], set()
    margin_phases = set()
    for _ in range(285):
        # Render every frame once the right edge clears the deck. A later
        # restore of the title tiles must never hide a bad first frame.
        reveal = bool(exit_path and m[0xff40] & 32 and exit_path[-1] >= 104)
        held = bool(exit_path and exit_path[-1] == 0)
        g.tick(1, reveal or held)
        if held:
            # The bottom field is flipped. Check every visible pixel of
            # both three-pixel margins while the diagonal stripes move.
            frame = g.screen.image.convert("RGB")
            inset = 48 if crib else 16
            for y, color in [(13, (32, 72, 144)), (112 if crib else 128, (120, 32, 80))]:
                band = frame.crop((inset, y, 160-inset, y+3))
                assert band.getcolors() == [(band.width*3, color)], (rom, y, band.getcolors())
            margin_phases.add(frame.crop((inset, 8, 160-inset, 13)).tobytes())
        if reveal:
            cards.check(g.screen.image, 72, 62 if crib else 40, 52, 'normal', 'reveal')
        # The next message reuses the window. Check release at the end of the wipe.
        if exit_path and exit_path[-1] >= 159 and not m[0xff40] & 32:
            break
        if m[0xff4a] or not (m[0xff40] & 32):
            continue
        x = m[0xff4b] - 7
        if 0 < x < 160:
            for j in range(18):
                a = 0xfe00 + 4*j
                assert tuple(m[a:a+4]) == (16+8*j, x+4, 18, 7), (game, x, j, m[a:a+4])
        if m[0xff40] & 8:
            assert m[0xff43]+x == 160
            entrance.append(x)
        else:
            exit_path.append(x)
            if x == 0:
                stripes.add(bytes(m[1, 0x8f80:0x9000]))
                if len(exit_path) == 12:
                    for who in range(2 if crib else 4):
                        col = 8 if crib else (12 if who & 2 else 4)
                        off = 0x9c00 + 32*(11 if who & 1 else 2) + col
                        for j in range(12):
                            t = m[0, off+j%4+32*(j//4)]
                            start = who*192+j*16
                            assert bytes(m[0,0x9000+t*16:0x9010+t*16]) == heads[start:start+16]
    assert entrance == sorted(entrance) and entrance[0] == 0 and entrance[-1] == 160
    assert exit_path == sorted(exit_path) and exit_path[-1] >= 159
    assert len(set(entrance)) >= 18 and len(set(exit_path)) >= 18
    assert len(margin_phases) >= 8, (rom, len(margin_phases))
    assert exit_path.count(0) >= 60 and len(stripes) >= 8
    assert m[0xff4a] == (0 if crib else 32) and m[0xff43] == 0 and not m[0xff40] & 32
    print(rom, 'settings' if settings else 'direct', exit_path.count(0), 'full-screen frames')
    g.stop(False)


for game in ('Euchre', 'Cribbage'):
    for directory, settings in [('.', False), ('../classic', True)]:
        verify(game, directory, settings)
