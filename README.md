# Global Destruction (`HVSGD.DLL`)

Unified MajorBBS / Worldgroup source repository (DOS + NT + support utilities).

## Status Summary

| Field | Value |
|---|---|
| **Module / Game** | Global Destruction |
| **DLL / Binary ID(s)** | `HVSGD.DLL` |
| **Version(s)** | 1.02 |
| **DOS Platform** | Yes (BC++ 3.1 NE16) |
| **NT Platform** | Yes (BC++ 5.0 PE32, Worldgroup 3.x NT port) |
| **DOS Byte-Exact** | Tier 1 — Whole-DLL Exact (`cmp -s` exit 0) |
| **NT Byte-Exact** | N/A (new Worldgroup 3.x NT port) |
| **Humanization** | Full |
| **Source Unification** | Unified single-source DOS + NT (`#ifdef GCWINNT`) |
| **Support Utilities** | `SRC/CRCTAIL.C` (CRC-16/ARC trailer tool) |

## Build & Verification

```bash
RETRO_WORKSPACE=/path/to/workspace python3 build.py                 # build & verify all targets (DOS, NT)
RETRO_WORKSPACE=/path/to/workspace python3 build.py --target dos    # DOS only (or BUILD_TARGET=dos)
RETRO_WORKSPACE=/path/to/workspace python3 build.py --target nt     # NT only  (or BUILD_TARGET=nt)
```

For native Windows builds of the Worldgroup 3.x NT port, run `nt\BUILD.BAT` with Borland C++ 5.0 (`BC5`) and the Worldgroup 3.x SDK (`WGDEV`). See `RELEASE_NOTES.md` for NT port details and sysop installation instructions.

Original per-target handoff and recovery notes are preserved in `HANDOFF.md` and `nt/`.

## Known Original Bugs & DOS/NT Notes

> Preserved verbatim to maintain byte-exactness (`cmp -s` exit 0) against the original binary.

- **Documented match-only forms, quirks & divergences (from original handoff/recovery docs):**
  - *Build and check:*
    - Not used in the original either:** `RandomString()`, `ListDefense()`, `DumpMemory()` (`HVSGD.CPP`), `CountDefense()`,
    - `PROKEY.CPP` is the original activation check, unchanged in effect. This file does not describe how codes are made.

## Preservation & Rights Disclaimer

I claim **no ownership, copyright, or rights of any kind** over this software or this reconstructed source code. All rights remain with the original author(s) and rights holder(s).

This full decompilation is shared solely for historical preservation, education, bug fixing, and keeping decades-old software running on modern systems where the original source code is no longer publicly available. With modern LLMs, anyone can already decompile legacy binaries like this on their own—by sharing the finished reconstruction, I hope to save others from repeating the exact same compute-heavy experiments, wasting time, money, and electricity, and driving up power and GPU prices for everyone else.

- **If you are the original rights holder and lost your source code:** You are completely free to take this reconstruction and make it your own.
- **If you are the original rights holder and do not want this code hosted here:** Please contact me and I will gladly remove the reconstructed source code right away. If removed, I will replace it with a deterministic decompiler and script pipeline so that anyone who already owns an original binary can regenerate the code locally without needing an LLM—avoiding the wasted power, money, time, and hardware/energy cost of repeating the work.
