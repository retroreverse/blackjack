# BlackJack 3.00 for Worldgroup NT (1997-01-13): HANDOFF (2026-12-23)

**Status: byte-identical.** `out/ttibj.DLL` is TLINK32's own output, 24,576 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `cb78f2f75a776457c5991b8c9693d3eb0a87864978e2ec6c95eaa42280e51f66`.

    python3 build.py             # deletes ref/, obj/, out/ and .wine/, rebuilds everything, compares; exit 0 = identical
    python3 compare.py -r        # whole file against a fresh extraction, then section by section

The reference is in `BLAKJACK.Z` (InstallShield 3) of `BlackJack 3.00 NT.zip`; `tools/iszextract.py` unpacks it. The
archive is only read.

## Files

- `src/BLAKJACK.C`, `BLAKJACK.H`: the game for terminals. `src/BJAGENT.C`: the agent for the Windows client, and the
  card rules both share.
- `src/LICENSE.H`: the activation check, included by `BLAKJACK.C`. **Do not publish or commit it.** The same goes for
  `ref/`, `obj/`, `out/` and `vendor/` (vendor files).
- `archive.py` reads the release. `tools/`: `fdiff.py` (code differences by function; constants of the activation check
  are masked), `dis.py`, `find.py`; working aids, only `iszextract.py` is part of the build.

The message numbers (`TTIBJ.H`) are generated from the release's `TTIBJ.MSG`.

## Toolchain (the same as Tournament Othello 3.00 NT)

Borland C++ 5.0, first release (`research/nt-gsbl/toolchain/BC50`), under Wine. `build.py` checks the hashes.

- `BCC32 -c -w -w-pro -w-sig -w-par -3 -a8 -WM -D_RTLDLL -DGCWINNT -d -K -k- -N- -Ob -Oe -Ot -Ol -Oc -Z -Om`
- `TLINK32 -Tpd -ap -c -m -V3.10`, no `.DEF` file: `c0d32.obj BLAKJACK.OBJ BJAGENT.OBJ`, then
  `cw32mti import32 WGSERVER GALGSBL`. The output name must be `ttibj.DLL`, in this spelling: it is in the export table.
- libfaketime holds 1997-01-13 13:12:08 (UTC). TimeDateStamp `6984222d` is Borland's: DOS date in the low word, DOS time
  in the high word.
- Wine: prefix `.wine/` here, `winemenubuilder.exe=d`; `wineserver -k` runs only with that prefix.

**`BLAKJACK.C` includes the agent headers (`cvtapi.h`, `gcsp.h`, `gcspsrv.h`) although it needs nothing from them.**
Without them the DLL does not match: BCC32 compiles `print_card()` differently. Othello has the same effect. That the
vendor included them is only an inference.

## Differences from the DOS source (`../blackjack-dos/SRC`)

The game, its texts, its commands and its message numbers are the same. What differs:

- `int` stays `int` (32 bits here). 16 bits wide are: `use_credits`, `use_log`, the flags in the records of the users,
  `alive` in `client_finish`, the results of `can_afford` and `is_registered` (all `GBOOL`), and in the answers to the
  client `use_credits`, `is_sysop` and `percent` (`SHORT`, so the client gets the same layout as from DOS).
- `shuffled` is not in `struct table` but beside it, with the other flags. In the DOS DLL both give the same layout.
- `print_card` keeps the suit in one byte (`char suit[1]`); see below. The DOS source has two.
- `shuffle` clears 312 bytes, `CARDS*DECKS*sizeof(SHORT)`.
- `LICENSE.H` has its own constants, four of them, read from the released DLL.
- Same logic, other form, because BCC32 compiles the forms differently: `print_card`, `take_bet`, `hand_total`,
  `client_insure`, `agent_read`, `agent_write`, `is_registered`. Whether these forms also give the DOS module was not
  tried.

## Found in the original, and kept

- `print_card` copies the suit, a character and its terminator, into one byte. The terminator falls on the low byte of
  the saved EBP. What that does on a live server was not tested.
- `shuffle` clears 312 bytes, the shoe has 208: the player's first two hands are cleared too (DOS: three times the shoe).
- The other oddities in the DOS handoff are here too, except its remark on `MIN` and `MAX`: `%d` for a `long` is
  harmless on NT.

The match proves code and data, not names, comments or layout. The DLL was not run on a BBS. Nothing outside this
directory was changed, apart from scratch files, and nothing was committed.
