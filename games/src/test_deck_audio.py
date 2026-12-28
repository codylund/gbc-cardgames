"""Check shuffle and deal cues in real cartridge audio at both card speeds."""
from pathlib import Path
import re
from pyboy import PyBoy


def verify(game, folder, fast):
    symbols = {n: int(a, 16) for a, n in re.findall(
        r'([0-9A-F]{8})  _(\w+)', Path(game + '.map').read_text())}
    gb = PyBoy(str(folder / (game + '.gbc')), window='null', sound_emulated=True)
    gb.set_emulation_speed(0)
    events, peaks = [], []
    def capture(name):
        events.append((name, frame, gb.register_file.A))
    for name in ('flick', 'dealSoun', 'tone'):
        addr = symbols[name]
        gb.hook_register(addr // 16384, addr, capture, name)
    frame = -1
    # The title deals five cards, then sounds a two-channel welcome chord.
    welcome = []
    for frame in range(340):
        gb.tick(1, False, True)
        if gb.memory[0xff26] & 3 == 3 and gb.sound.ndarray.max():
            welcome.append(frame)
    assert [i for name,t,i in events if name == 'dealSoun'] == list(range(5))*5
    assert len(welcome) >= 8 and events[-1][1] <= welcome[0] and welcome[-1] < 330
    events.clear()
    gb.memory[symbols['fastCard']] = fast
    cards = 5 if game == 'Euchre' else 12
    for frame in range(1200):
        if frame % 40 == 0:
            gb.button('a', 4)
        gb.tick(1, False, True)
        peaks.append(int(gb.sound.ndarray.max()))
        if events and events[-1][0] == 'dealSoun' and not gb.memory[symbols['dealing']]:
            gb.tick(1, False, True)
            peaks.append(int(gb.sound.ndarray.max()))
            break
    gb.stop(False)
    flicks = [(t, i) for name, t, i in events if name == 'flick']
    assert [i for t,i in flicks] == [0,1]*9+[2], events
    start = flicks[0][0]
    assert [t-start for t,i in flicks] == [0,4,7,10,12,15,17,19,21,23,25,27,29,32,34,37,40,44,49]
    assert not any(name == 'tone' and t >= start for name,t,i in events)
    cues = [(t,i) for name,t,i in events if name == 'dealSoun']
    assert [i for t,i in cues] == list(range(5))*cards, cues
    for offset in range(0,len(cues),5):
        t = cues[offset][0]
        assert [f-t for f,i in cues[offset:offset+4]] == [0,1,2,3], cues
        flight = 8 if fast else 16
        assert flight <= cues[offset+4][0]-t <= flight+2
    for t,i in flicks + cues:
        assert max(peaks[t:t+2]) > 0, (game, t, i)
    print(folder, game, fast, 'shuffle and', cards, 'deals passed', flush=True)


for game in ('Euchre','Cribbage'):
    for fast, folder in enumerate((Path('.'), Path('../classic'))):
        verify(game, folder, fast)
