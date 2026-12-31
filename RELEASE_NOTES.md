# Release Notes — Global Destruction 1.02 — Worldgroup 3.x NT Port (`HVSGD.DLL`)

## What's Fixed / New in This Release

- **New Worldgroup 3.x NT Port:** Added a native 32-bit Worldgroup 3.x NT build of `HVSGD.DLL` (53,250 bytes, exporting `_init__gd`, `_hc_mapp`, and `_hc_hyper`) using Borland C++ 5.0 (`BCC32` + `TLINK32`) along with `nt/build.py`, `nt/BUILD.BAT`, `nt/HVSGD.DEF`, `nt/HVSGD.H`, and `nt/wg3_compat.c`.
- **Freshly Compiled Message Catalog:** Built `HVSGD.MCV` (88,054 bytes) from the original `HVSGD.MSG` using `WGSMSX.EXE`.
- **Unified Single-Source Tree:** Minimal `#ifdef GCWINNT` guards in `SRC/` keep the original MajorBBS 6 DOS `HVSGD.DLL` (71,356 bytes) 100% byte-identical (`cmp -s` exit 0).

## DOS vs NT Behavioral & Compatibility Choices

- **Win32 Fiber Coroutines (`HYPER.CPP`):** Replaces the DOS 16-bit Phar Lap segment-cloning stack switcher (`DosAllocSeg`/`DosGetSegDesc`/`HSJUMP.ASM`/`SETJMP.ASM`) with native Win32 Fibers (`ConvertThreadToFiber`, `CreateFiber`, `SwitchToFiber`, `DeleteFiber` resolved dynamically from `KERNEL32.DLL`) so each user session and the background coroutine run on proper Win32 stacks with intact SEH/TEB state. Uses `hrtval()` for time-slicing and `&actdet` directly from `majorbbs.h`.
- **256-Line Safety:** Uses `usroff()` instead of direct `user[]` array indexing across `SRC/HVSGD.CPP` and `SRC/MAPP.CPP` on Worldgroup 3.x NT.
- **Btrieve / DFA Compatibility (`nt/wg3_compat.c`):** Maps all `btfile` Btrieve calls (`opnbtv`, `clsbtv`, `setbtv`, `rstbtv`, `updbtv`, `upvbtv`, `insbtv`, `invbtv`, `delbtv`, `omdbtv`, `llnbtv`, `obtbtv`, `qnpbtv`, `gabbtv`, `aabbtv`, `absbtv`, `cntrbtv`, `qrybtv`) to Worldgroup 3.x DFA APIs (`dfaOpen`, `dfaSetBlk`, `dfaAcqLock`, `dfaGetAbs`, `dfaQuery`, etc.), including safe scratch-buffer handling when `NULL` record pointers are passed (e.g., `scores.get_eq(NULL, ...)` and `WaitRecord()`).
- **Exact On-Disk Score Record Layout:** `struct score` in `SRC/GD.H` uses `#pragma pack(push, 1)` on NT so `sizeof(struct score)` remains exactly 46 bytes (`userid[30]` + four 32-bit `unsigned long` counters), matching the original `HVSGD.VIR` / `HVSGD.DAT` Btrieve layout without conversion.
- **Message Handle & Varargs (`MSGFILE.CPP`):** Uses `HMCVFILE` for `msgfile::mb` and standard `<stdarg.h>` `va_start`/`va_end` on NT.
- **Optional Debug Add-on (`HVSDBG.C`):** Replaces Phar Lap `DosLoadModule`/`DosGetProcAddr` with Win32 `LoadLibraryA("HVSDEBUG.DLL")` / `GetProcAddress`.
- **CRC-16/ARC Integrity Trailer (`PROKEY.CPP`):** `nt/build.py` and `nt/BUILD.BAT` append the 2-byte CRC-16/ARC trailer checked by `CheckFile()` at startup, and `CheckFile()` guards `fp == NULL` before `filelength(fileno(fp))` on NT. The original activation check in `PROKEY.CPP` is preserved verbatim.
- **Module Callback Return Types:** Uses `GBOOL` (`short`) for `struct module` boolean callbacks (`HSLineInput`, `AppInject`, `entryfn`) on Worldgroup 3.x NT.

## Built-vs-Copied Asset Manifest (`global-destruction-nt-port-nt.zip`)

### Built from Source
| File | Size (bytes) | Origin |
|---|---:|---|
| `HVSGD.DLL` | 53,250 | Freshly compiled from `SRC/*.CPP`, `SRC/HVSDBG.C`, and `nt/wg3_compat.c` (Borland C++ 5.0 `BCC32` + `TLINK32`) with CRC-16/ARC trailer |
| `HVSGD.MCV` | 88,054 | Freshly compiled from `HVSGD.MSG` via `WGSMSX.EXE` |

### Copied Unaltered from Original `Global Destruction 1.02 DOS.zip`
| File | Size (bytes) | Purpose |
|---|---:|---|
| `HVSGD.MDF` | 295 | Worldgroup / MajorBBS module definition file |
| `HVSGD.MSG` | 109,752 | Message & configuration catalog source |
| `HVSGD.VIR` | 2,560 | Virgin Btrieve score database template (`HVSGD.DAT`) |
| `HVSGD.DOC` | 558 | Online user manual |
| `HVSGDSYS.DOC` | 24,417 | Original sysop documentation |

### Documentation
| File | Purpose |
|---|---|
| `RELEASE_NOTES.md` | This changelog, compatibility notes, manifest, and install guide |

## Sysop Installation

1. Back up any existing `HVSGD.*` files in your Worldgroup server directory.
2. Unzip `global-destruction-nt-port-nt.zip` into your Worldgroup 3.x NT server directory (do not overwrite an existing `HVSGD.DAT` if upgrading an active installation).
3. Run Worldgroup Configuration (`WGSETUP` / `CNF`) to verify module options (`GDTABLES`, `WARLEN`, `VIRKICK`, `GDNOISE`, `GDVHIGH`, `GDWARNT`, `GDMAXW`, and `ACTCODE`), then add Global Destruction to your menu tree and restart the BBS.
4. To reproduce the original unmodified DOS 1.02 shipping binary, check out the frozen `byte-exact-1.02` tag in this Git repository.
