"""Replay the public ROMs in PyBoy and refresh only the README gallery."""
from PIL import Image

from ui_baseline import ROOT, Game, cribbage, euchre, menus

OUTPUT = ROOT / "docs" / "screenshots"
# Map stable README filenames to the in-game checkpoints in ui_baseline.py.
GALLERY = (
    ("Euchre", "classic", euchre, {
        "euchre-matchup": "matchup",
        "euchre-play": "follow-suit",
        "euchre-trick": "trick-silver",
    }),
    ("Cribbage", "types", cribbage, {
        "cribbage-discard": "confirm",
        "cribbage-pegging": "thirty-one",
        "cribbage-count": "count-1-2",
    }),
)


def main():
    images = {}
    for game, style, play, shots in GALLERY:
        session = Game(ROOT, game, style)
        try:
            play(session, menus(session))
            for filename, checkpoint in shots.items():
                images[filename] = session.frames[checkpoint]
        finally:
            session.gb.stop(False)

    # Finish both replays before replacing any files. Keep the CGB pixel grid.
    OUTPUT.mkdir(parents=True, exist_ok=True)
    for name, frame in images.items():
        path = OUTPUT / (name + ".png")
        frame.resize((320, 288), Image.Resampling.NEAREST).save(path)
        print(path.relative_to(ROOT))


if __name__ == "__main__":
    main()
