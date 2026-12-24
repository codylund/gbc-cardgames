"""Run against freshly built ROMs and matching linker maps."""
from pathlib import Path
import subprocess
import sys

games = Path(__file__).resolve().parent / "games"
checks = [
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
