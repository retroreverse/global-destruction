# Global Destruction 1.02 (The Major BBS 6 DOS) / global-destruction-dos: HANDOFF (2026-12-23)

**Status: byte-identical. `HVSGD.DLL` equals the released DLL (`cmp -s` exit 0).** The two-byte CRC-16/ARC trailer is the
publisher's; it is computed from TLINK's output and appended (see "CRC trailer"). One object file has its fixup records
put in BCC's order before the link (see "PROKEY").

| | Bytes | SHA-256 |
|---|---:|---|
| Original `HVSGD.DLL` (from the release archive) | 71,356 | `05f6931e9edf6f4e2b7d4fc26fd6ba4b976237cac60fa9b7430aa4a7993de4dc` |
| Built `HVSGD.DLL` | 71,356 | `05f6931e9edf6f4e2b7d4fc26fd6ba4b976237cac60fa9b7430aa4a7993de4dc` |
| TLINK output (`obj/LINKED.DLL`), before the trailer | 71,354 | `8fea46c9ac359583832c3febd9cd4708701d3b62007d4a73f79e18bbab52c3c6` |

- **Target version:** 1.02 for The Major BBS 6 DOS; the DLL holds the version text `1.02`.
- **Archive:** `/home/retroreverse/Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Global Destruction/Global
  Destruction 1.02 DOS.zip`, SHA-256 `6cebc4c44e08448b627ebe4db3fcaf89c57a4c957915650708163d047b77c183`.

## Build and check

    python3 build.py        # deletes obj/ and the DLL, rebuilds everything, compares (about 7 s); exit 0 = identical
    python3 compare.py      # segment by segment, then the trailer
    cmp -s ref/HVSGD.DLL HVSGD.DLL; echo $?

`build.py` takes the original DLL and `HVSGD.MSG` from the archive into `ref/`. The DLL is read only for the hash check
and the comparison. `HVSGD.MSG` is an input: the SDK's `BBSMSX` makes the message-number header `HVSGD.H` from it.

## Verification (clean rebuild)

- `cmp -s` exit 0 against `ref/HVSGD.DLL` and against a separate extraction from the archive.
- Header and NE tables: 0 of 512 bytes differ. 13 of 13 segments equal; 2,271 relocation records equal, in the same order.
- 9 files compiled (8 modules and `CRCTAIL`), 0 errors, 10 compiler warnings, all "declared but never used".
  TASM, TLIB and TLINK: no errors, no warnings.
- `SRC/` searched: no `asm`, `__emit__` or `#pragma` in the C and C++ files, no `db`/`dw`, no run of three hex bytes.
- The DLL was not run on a BBS.

## Toolchain

All vendor tools, run in DOSBox Staging from the read-only kit `research/point-patches-fromtag/work/td/build/drive`.

| | |
|---|---|
| Compiler | Borland C++ 3.1 `BCC.EXE` (`87c6dfbad817`), huge model, 286; options of the SDK's `MAKDLL.CFG` (`prepare.py`, `CFG`) |
| Assembler | TASM 3.1 (`80534cd6a1e2`), `/ml` |
| Linker, librarian | TLINK 5.1 (`ab8b8b96c1bd`), `/Twd /s /n`; TLIB 3.02 (`619d266dd612`) |
| Start-up object | Phar Lap 286 `BC3\LIB\C0PHDLL.OBJ` (`6a22aed8ab93`), the vendor's own |
| Phar Lap libraries | `PHAPI.LIB` (`9a3858381611`), `BCH286.LIB` (`290243b6a0da`) |
| Major BBS 6.2 SDK | headers, `GALIMP.LIB` (`f2dbdf67b221`), `GSBLIMP.LIB` (`b2d1d7eba42b`), `BBSMSX.EXE` (`dec916da1c16`) |

Link line: `C0PHDLL HVSGD PROKEY PLAYERS MSGFILE MAPP BTFILE SETJMP`, then the libraries `PHAPI GALIMP GSBLIMP BCH286 HVS`.
`HVS.LIB` holds `HVSDBG` and `HYPER` and is made by TLIB in the build.

**Why a library:** segment 1 of the original starts with 16 zero bytes in front of the start-up code. TLINK 5.1 writes
them when it follows the DOSSEG record in `C0PHDLL.OBJ`. Here it does so only when ordinary objects come from a library
behind the import libraries. With the two objects linked by name, or with `HVS.LIB` first, the 16 bytes are missing. That
is an observation, not documented behaviour. The library's name, and whether it held only these two objects, are guesses.

## CRC trailer

The released DLL is two bytes longer than its NE image. The last two bytes, `60 27`, are the CRC-16/ARC (polynomial
0xA001, start value 0, low byte first) of the 71,354 bytes before them. This is the publisher's own value: the module
reads its file at start-up and checks it (`PROKEY.CPP`, `CheckFile`).

TLINK cannot write it. `SRC/CRCTAIL.C`, compiled with the same BCC and run in DOSBox, reads the DLL TLINK has just
written, computes the value and appends it. The value is not stored in the sources or the scripts. It is the only step
after the link.

## Assembler

The C and C++ files hold no inline assembler. Four routines are in separate assembler files:

| File | Routine | How it gets in |
|---|---|---|
| `SETJMP.ASM` | the module's own `setjmp()` and `longjmp()` | an object of its own |
| `HSJUMP.ASM` | the switch to a session's stack | merged into `HYPER` |
| `PKMARK1.ASM`, `PKMARK2.ASM` | two routines nothing calls (`in` and `into` instructions) | merged into `PROKEY` |

Merged means: the routine lies inside another module's code segment, so `build.py` compiles that module with `BCC -S`,
`prepare.py` (`merge`) puts the routine into the assembler output, and TASM assembles the result. In the original these
three were most likely inline assembler or `__emit__` in the C++ files. `HYPER.CPP` also reads SS once, through the
pseudo-register `_SS`.

### PROKEY

The relocation order shows that BCC wrote `PROKEY.OBJ` itself in the original. Ours comes from TASM, which gives the same
code but lists the fixups in another order. So `fixorder.py`, a script of this project, writes the object again before the
link: the same code bytes and the same 79 fixups, in BCC's record layout (1,024-byte records, fixups from last to first).
Without this step 204 bytes of relocation records in segment 3 stand in another order; code and data are the same.
The alternative is `__emit__` in `PROKEY.CPP` with a direct BCC compile. It was not used because the job asked for no
assembler in C.

## Source: what is certain and what is not

The sources were written from the DLL. The exact match proves the code and data, not the names, comments or layout.
Command, card and message names come from the DLL and `HVSGD.MSG`; names of routines and variables are ours.

- **`NOTRACE()` (`GD.H`)** is an empty test, `if ((done) == 0) { ; }`. The compare is in the original at the end of six
  routines; what stood there is not known, a debugging macro is a guess.
- **Shape only:** `in=in;` in `TryIntercept()`, the huge-pointer comparison in `GetLine()`, empty `case 0:` and `default:`
  branches, and the block scope of variables follow the compiler's code.
- **Not used in the original either:** `RandomString()`, `ListDefense()`, `DumpMemory()` (`HVSGD.CPP`), `CountDefense()`,
  `CountOffense()` (`PLAYERS.CPP`) and five tables in `PROKEY.CPP`. They are the ten warnings.
- `PROKEY.CPP` is the original activation check, unchanged in effect. This file does not describe how codes are made.

## Files

`build.py`, `prepare.py`, `fixorder.py`, `dos.py` (DOSBox runner), `extract_ref.py`, `compare.py`, `ne.py` (NE reader),
`SRC/`, `ref/` (original), `obj/` (last build), `HVSGD.DLL`. Nothing outside this directory was changed, apart from
scratch files. Nothing committed.
