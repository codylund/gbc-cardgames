# Pocket Table

Two standalone Game Boy Color games with a touch-friendly browser emulator. Each game fits in a 32 KiB cartridge and builds with two suit sets.

- **Euchre** has four seats, legal-card selection, both bowers, two bidding rounds, lone hands and team scoring. Tap A to order up or call, press B to pass, or hold A for five seconds to go solo.
- **Cribbage** has two players, animated discard selection, pegging, hand and crib counting, and a review page for each count.

Use the **ROM** download button below the emulator to save the selected game and suit set as a `.gbc` file.

Press **A** to play or **B** to open settings. The [player guide](games/Readme.txt) covers controls and rules. Both games keep matches in memory. Refreshing the browser resets them.

## Screenshots

**Euchre · Classic suits**

<p>
  <img src="docs/screenshots/euchre-matchup.png" width="32%" alt="Red and Kris face Ethan and Silver in the opening matchup">
  <img src="docs/screenshots/euchre-play.png" width="32%" alt="Two legal cards and three dimmed cards while following suit">
  <img src="docs/screenshots/euchre-trick.png" width="32%" alt="Silver’s trick banner with the winning card">
</p>

**Cribbage · Element suits**

<p>
  <img src="docs/screenshots/cribbage-discard.png" width="32%" alt="Two raised cards ready to discard to the crib">
  <img src="docs/screenshots/cribbage-pegging.png" width="32%" alt="Four pegging cards and a running total of 31">
  <img src="docs/screenshots/cribbage-count.png" width="32%" alt="A three-card run under the scoring spotlight">
</p>

[Refresh these screenshots](#refresh-the-screenshots)

## Build

Use Linux, Python 3.10 or newer, GNU Make and [GBDK 2020 version 4.4.0](https://github.com/gbdk-2020/gbdk-2020/releases/tag/4.4.0). Set GBDK to the unpacked directory containing bin/lcc and bin/gbcompress.

```sh
export GBDK=/opt/gbdk
make
```

Open `dist/PocketTable.html` in a browser, or load a ROM on a CGB-compatible emulator or flash cartridge.

| Suits | Euchre | Cribbage |
| --- | --- | --- |
| Element icons | `games/Euchre.gbc` | `games/Cribbage.gbc` |
| Classic | `classic/Euchre.gbc` | `classic/Cribbage.gbc` |

## Tests

Install a host C compiler and Node.js 20 or later. From the project root, run these commands after building.

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r requirements-dev.txt
make check
```

Use `make test` to rebuild first. See [ROM regression tests](TESTING.md) for the screen references, CPU fixtures and failure artifacts. Linker maps must match the tested ROMs. [Individual commands](games/Building.txt) are useful when working on a single animation.

- Host C tests exercise trump, legal moves, pegging and scoring, including 50,000 sampled combinations.
- PyBoy runs the ROMs headlessly. The tests cover full games, pickups from all four seats, every pair of Cribbage discards, centered hands, motion, rail overlap, banners and scoring screens.
- Node runs the same binjgb WebAssembly core as the browser. The Euchre checks inspect frames for flashes, interrupted borders and cards covering players.

The browser player is for manual testing only. Automated gameplay tests drive the cartridges directly. For Cribbage, PyBoy compares the row and total after cards five through eight against [reference images](games/src/screens) at both speeds and with both suit sets. A mismatch saves the expected row, the actual row and a pixel difference in `test-results/`. GitHub Actions uploads those images as `pegging-screen-diffs`.

### Refresh the screenshots

With GBDK configured and the test dependencies installed, run `make screenshots` to rebuild the cartridges and capture all six images. If the ROMs and linker maps are already current, run `python3 capture_screenshots.py` directly.

[The capture script](capture_screenshots.py) replays both games in PyBoy and saves crisp 2× PNGs in [docs/screenshots](docs/screenshots). It leaves the regression references untouched. Review and commit the updated PNGs with your UI changes.

## Pull requests and releases

[Validation](.github/workflows/validate.yml) runs on pull requests, pushes to main and manual runs from the Actions tab. It builds from source, runs the test suite, compares each cartridge to the copy in the browser player, and uploads the files as the `pocket-table` artifact for 14 days.

[Releases](.github/workflows/release.yml) run when you push a stable version tag matching `vMAJOR.MINOR.PATCH`, such as `v1.0.0`. The tagged commit runs the same validation. On success the release job verifies the checksums and publishes the tested artifact with generated notes. Each release includes four individual ROMs, the offline player, a bundle with the guide and emulator license, and `SHA256SUMS`.

To preview the files locally after a successful build and test, run `python3 package_release.py` and inspect `dist/release/`.

### Protecting main

The [branch ruleset](.github/rulesets/main.json) requires a pull request, an up-to-date branch and a passing **Build and test cartridges** check from GitHub Actions. It also blocks force pushes and deletion. A solo maintainer can merge a passing PR without a second reviewer.

Committing the file does not activate protection. A repository administrator can import it under **Settings → Rules → Rulesets → New ruleset → Import a ruleset**, choose **Active** and save. Alternatively, create it once with the GitHub CLI from the repository root.

```sh
gh api --method POST repos/codylund/gbc-cardgames/rulesets --input .github/rulesets/main.json
```

## Shared code

[hand.h](games/src/hand.h) centers the hand on the 160-pixel display. Each 16-pixel card adds eight pixels on either side of center. Five pixels of each card cover the near rail. Card selection, dimming, and restoring the rail use the same renderer in both games.

[table.h](games/src/table.h) handles the shared scene and flights. Euchre uses a sliding tile strip in [motion.h](games/src/motion.h) so a six-card pickup fits within hardware sprite limits. Cribbage uses sprite groups for simultaneous discard and pegging movement. [cards.h](games/src/cards.h) handles sorting, removal, wrapping and navigation across legal slots. The [Euchre CPU](games/src/euchre_cpu.h) and [Cribbage CPU](games/src/cribbage_cpu.h) use their own rules and deal state. The game loops own input, timing and animation.

## Artwork and emulator

The public build generates its own players, compass card backs, borders and lettering. No commercial game files are required. Keep any custom tile files local. Generated graphics, game ROMs and browser builds are ignored by Git.

The browser uses [binjgb](https://github.com/binji/binjgb) by Ben Smith under its [MIT license](LICENSE.binjgb).
