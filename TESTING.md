# Pocket Table regression tests

Run `make test` following the [build instructions](README.md#build). Use `make check` when the cartridges and linker maps already match. The required **Build and test cartridges** check runs this suite on pull requests. The browser player is for manual testing only.

## Screen references

[ui_baseline.py](ui_baseline.py) runs the cartridges in PyBoy and uses Game Boy button presses. Each sheet reads left to right, top to bottom. Each image stores the checkpoint names in the PNG metadata. The last row can have empty cells.

| Game | Checkpoints per style | Element suits | Classic suits |
| --- | ---: | --- | --- |
| Euchre | 28 | [Sheet](games/src/screens/Euchre-types.png) | [Sheet](games/src/screens/Euchre-classic.png) |
| Cribbage | 33 | [Sheet](games/src/screens/Cribbage-types.png) | [Sheet](games/src/screens/Cribbage-classic.png) |

The original references came from the cartridges built before the CPU and hand refactor, at `c29e4ab`. The current sheets include the updated portraits and team colours, the Ethan rename and matching Euchre badges. The emulator also checks the two badges pixel by pixel and verifies team colours independently of the reference sheets. Fixed shuffle seeds and selected dealer or match-point scores make rare situations repeatable. The script saves and restores states in memory to explore branches. The game performs the deal, selects CPU moves, animates cards and calculates points. The separate `games/verify.py` tests play full matches without these shortcuts.

| Area | What would fail the suite |
| --- | --- |
| Both games | Missing action sweep or incorrect opening portraits, changed titles, settings, help, frame choices, score badges, card colors, final results or inability to start another match |
| Euchre bidding | Missing matchup or CPU pass notice, redundant player pass or discard dialogs, misaligned solo hint, damaged next-hand buttons, incorrect five-second solo threshold, missing A dismissal, original suit offered in round two, broken redeal or forced dealer, incorrect pickup, active seat during a partner's solo |
| Euchre play | Selection of a dimmed card, incorrect trick winner, premature banner dismissal, wrong team award or final score |
| Cribbage table | Off-center deck, missing discard frame, a tie that fails to recut, exposed opponent cards, discard edit or confirmation errors, illegal peg selection, duplicate Go, wrong 15, pair, last card, 31 or heels award |
| Cribbage review | Off-center crib badge, missing spotlight, wrong portrait or starter, misplaced arrows or dots, incorrect summary or score, repeated points on review, incorrect next dealer |

The frame and sprite tests under `games/src/test_*.py` also check in-between motion, card overlap through eight plays, all discard pairs, chips, ribbon coverage, score flights and fixed controls during a summary slide. The binjgb tests read frames directly from the emulator.

### Card rendering

[CardPixels](games/src/card_pixels.py) decodes all 52 faces and the back from each built cartridge. It checks the 13×20 silhouette, solid fill, continuous one-pixel border and offset shadow. Only the padding can use transparent ink. These rules are independent of the recorded screenshots.

The emulator compares every visible pixel of standard cards in the bidding, pickup, follow-suit, discard, pegging and winner views. This includes the last three rows of gold and grey fill over the wooden rail. The hand replay checks moving faces and backs frame by frame and verifies that the player's Euchre card stops at (72, 64) without overshooting. Flips, folded stacks, partially covered cards and enlarged scoring cards have separate animation or screenshot checks.

A pixel failure reports the expected and actual colours and saves the frame in `test-results/flows/cards/`.

### Investigating failures

Run a single case from the repository root. Substitute either game and either style.

```sh
python3 ui_baseline.py Euchre types
python3 ui_baseline.py Cribbage classic
```

A failed comparison lists the affected screens and bounding boxes. Inspect the expected, actual and difference PNGs under `test-results/flows/` or download the `rom-screen-diffs` artifact in Actions. Input or timing failures save the last screen. Compare named screens before changing references.

For an intentional visual change, run the affected command with `--record` locally, inspect the sheet and rerun without the flag. CI rejects recording. To reproduce references from an earlier checkout, pass `--rom-root /path/to/checkout` containing its built `games/` and `classic/` folders and matching maps. Use the public graphics for committed sheets.

## Decision tests

Run `cd games/src && python3 tests.py` with a C compiler. The tests compile the same decision headers as the ROMs. They run independently of the LCD and button loop, but the CPU routines still read the current hand and deal state.

- [Euchre fixtures](games/src/test_euchre_cpu.inc) check passes, both rounds, pickup bonuses, forced calls, the solo threshold, discards, leading, following suit, conserving trump and defending a partner's lead. A sweep checks legality for every CPU seat, trump, lead, hand size and winning strength on a fixed set of hands.
- [Cribbage fixtures](games/src/test_cribbage_cpu.inc) check the 60-step discard search for both crib owners, expected utilities and selected slots. Pegging cases cover 5 and 21 avoidance, pairs through quads, runs, 15, 31, Go and ties. All 32 running totals are crossed with the 16 used-card masks.
- [Shared hand tests](games/src/tests.py) check sorting, removing every slot and cursor movement in both directions for all 120 nonempty masks across one to six cards.

These fixtures describe the current strategy. If a strategy changes, review the affected decisions before updating any downstream screenshots.
