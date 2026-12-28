"""Run against freshly built ROMs and matching linker maps."""
from pathlib import Path
import re
import subprocess
import sys

games = Path(__file__).resolve().parent / "games"
# Compare the actual three-frame plume shipped in both decks of both games.
plumes = set()
for game in ("Euchre", "Cribbage"):
    symbols = (games / (game + ".map")).read_text()
    start = int(re.search(r"([0-9A-F]{8})  _art ", symbols)[1], 16) + 60 * 16
    for folder in (games, games.parent / "classic"):
        plume = (folder / (game + ".gbc")).read_bytes()[start:start+48]
        assert len(plume) == 48 and len({plume[i:i+16] for i in range(0, 48, 16)}) == 3
        plumes.add(plume)
assert len(plumes) == 1, "Impact artwork differs across cartridges"

checks = [
    "src/test_deck_audio.py",
    "src/test_hand.py", "src/test_hand.py classic",
    "src/test_piles.py", "src/test_seats.py Euchre", "src/test_deal.py",
    "src/test_center.py", "src/test_center.py fast",
    "src/test_center.py classic", "src/test_center.py classic fast",
    "src/test_routes.py Cribbage", "src/test_routes.py Euchre",
    "src/test_trick.py", "src/test_trick.py solo classic",
    "src/test_matchup.py", "src/test_overlay.py", "src/test_overlay.py classic",
    "src/test_award.py", "src/test_review.py", "src/test_review.py classic",
    "verify.py Euchre", "verify.py Cribbage",
]
for test in checks:
    print(test, flush=True)
    subprocess.run([sys.executable, *test.split()], cwd=games, check=True)
for folder in ("games", "classic"):
    subprocess.run(["node", "test_banner.cjs", f"{folder}/Euchre.gbc"],
                   cwd=games.parent, check=True)
for game in ("Euchre", "Cribbage"):
    for style in ("types", "classic"):
        subprocess.run([sys.executable, "ui_baseline.py", game, style],
                       cwd=games.parent, check=True)
