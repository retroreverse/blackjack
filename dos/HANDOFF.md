# BlackJack 3.00 for Worldgroup 3 DOS (1997-01-13): HANDOFF (2026-12-23)

**Status: byte-identical.** `TTIBJ.DLL` is TLINK's own output, 33,284 bytes, `cmp -s` exit 0. No post-link step.
SHA-256, built and released: `8c6b1690410927629696192e6652901c75ed409cfa2baf69b7af6ec2c1d205c5`.

    python3 build.py        # deletes build/, ref/ and the DLL, rebuilds everything, compares; exit 0 = identical
    python3 compare.py      # whole file against a fresh extraction, then segment by segment

Archive (only read): `2 Modules/Games/BlackJack/BlackJack 3.00 DOS.zip`, the DLL is in its `BLAKJACK.ZIP`.

## Files

- `SRC/BLAKJACK.C`: the game for terminals (code segment 2, data segment 4). `SRC/BLAKJACK.H`: records, constants,
  shared variables.
- `SRC/BJAGENT.C`: the agent for the Windows client, and the card rules both share (segments 3 and 5).
- `SRC/LICENSE.H`: the activation check, included by `BLAKJACK.C`. **Do not publish or commit it.** The same goes for
  `TTIBJ.DLL`, `ref/` and `build/` (vendor files).
- `archive.py` reads the release, `prepare.py` stages the inputs, `dos.py` runs DOSBox, `ne.py` reads NE files.
- `analysis/fdiff.py` compares the two DLLs function by function, `analysis/view.py` lists the original. Neither
  prints the activation check.

The message numbers (`TTIBJ.H`) come from the release's `TTIBJ.MSG`, through the SDK's `WGSMSX.EXE`.

## Toolchain (the same as Tournament Othello 3.00)

| Tool | Version | SHA-256 starts |
|---|---|---|
| `BCC.EXE` | Borland C++ 5.0, run under Wine | `572bd0ef40a380cc` |
| `TLINK.EXE`, `IMPLIB.EXE` | 7.1.28.1 and its kit (Borland C++ 5.0, January 1996), DOSBox | `2c08d71aa70892d7`, `76bf4f869de38ccd` |
| `PHAPI.LIB` | Phar Lap 286 3.12, BC4 set | `9a3858381611d55b` |
| `TASM.EXE` | 4.0, start-up object only, DOSBox | `30b5dd70bb8d9770` |

Headers, `.DEF` files and `WGSMSX.EXE` are the Worldgroup 3.00 DOS SDK's. The flags are its `GCRULES.MAK`
(`OS=DOS MODEL=P`): `-2 -DGCDOS -DGCDOSP -DPACSOFT -P-c -d -DTSC_C -mh! -h -Tt -K -c -Ob -Oe -Os -k- -Ol -Op`, plus
warning switches and `-g0`. Link: `C0WGDLL BLAKJACK BJAGENT`, `PHAPI WGSERVER GALGSBL`, `/m /n /s /Twd`, `NODEF.DEF`.
No run-time library and no `FPDMY.OBJ` is linked. Other Borland versions were not tried.

**Reconstructed input:** the SDK links `bc5\lib\c0phdll.obj`, and no copy is known here. `C0WGDLL.OBJ` is assembled from
`research/dos-gsbl-wg3/src96/c0wgdll.asm` plus an empty `FARORDER` segment. It is the only assembly in the build; the
game sources have none.

## What is certain and what is not

The match proves code and data, not names, comments, layout or the split into files. The constants of `LICENSE.H` were
read from the released DLL; the check itself is C.

## Found in the original, and kept

- `shuffle` clears three times the size of the shoe, so it also clears most of the player's hands. It is only called
  between rounds.
- The client's insurance request is accepted without checking that the question was asked.
- The messages `MIN` and `MAX` print a `long` with `%d`.
- The messages `WELCOME`, `POSS`, `POSSBJ` and `YOUBUST` are never shown. `__csbj` is exported and empty.

Not done: the DLL was not run on a BBS. Nothing outside this directory was changed, apart from scratch files. Nothing
was committed.
