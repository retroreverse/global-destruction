"""Clean build of HVSGD.DLL, Global Destruction 1.02 (The Major BBS 6 DOS), then the comparison with the original.

    python3 build.py        # exit 0 only if the DLL is byte-identical

Steps: reference and message file from the release archive (ref/), stage obj/, DOSBox (BBSMSX, Borland C++ 3.1 BCC),
put the separate assembler routines into BCC's assembler output, DOSBox (TASM), put PROKEY.OBJ's fixups in BCC's order
(fixorder.py), DOSBox (TLIB, TLINK, CRCTAIL), compare.  The only step after TLINK is CRCTAIL, which appends the
CRC-16/ARC of the file just linked: the module checks it at start-up (PROKEY.CPP, CheckFile).  Nothing is taken from
the original DLL.
"""
import shutil, sys
from filecmp import cmp
from hashlib import sha256
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import dos, extract_ref, fixorder, prepare

HERE, OBJ = prepare.HERE, prepare.OBJ
TOOLS = {'BC31/BIN/BCC.EXE': '87c6dfba', 'BC31/BIN/TLINK.EXE': 'ab8b8b96', 'BC31/BIN/TASM.EXE': '80534cd6',
         'BC31/BIN/TLIB.EXE': '619d266d'}


def main():
    out = HERE / 'HVSGD.DLL'
    out.unlink(missing_ok=True)
    if OBJ.exists(): shutil.rmtree(OBJ)
    OBJ.mkdir()
    for tool, sha in TOOLS.items():
        assert sha256((dos.KIT / tool).read_bytes()).hexdigest().startswith(sha), tool
    extract_ref.main()
    prepare.main()
    dos.run(OBJ, 'COMPILE.BAT')
    errors = warnings = 0
    names = [o for o in prepare.OBJECTS if o not in prepare.ASSEMBLED] + ['CRCTAIL']
    for name in names:
        lines = (OBJ / f'{name}.LOG').read_text('latin1').splitlines()
        errors += sum(l.startswith(('Error', 'Fatal')) for l in lines)
        warnings += sum(l.startswith('Warning') for l in lines)
        made = OBJ / (name + ('.ASM' if name in prepare.MERGED else '.OBJ'))
        if not made.exists(): sys.exit('\n'.join(lines))
    print(f'{len(names)} files compiled, {errors} errors, {warnings} warnings')
    for name in prepare.MERGED: prepare.merge(name)
    dos.run(OBJ, 'ASSEMBLE.BAT')
    for name in prepare.BCC_LAYOUT:
        print(f'{name}.OBJ: {fixorder.order(OBJ / f"{name}.OBJ")} fixups in the order BCC writes them')
    dos.run(OBJ, 'LINK.BAT')
    for d in OBJ.glob('xdg-*'): shutil.rmtree(d)
    for log in ('TASM', 'TLIB', 'LINK', 'TAIL'):
        text = (OBJ / f'{log}.LOG').read_text('latin1') if (OBJ / f'{log}.LOG').exists() else 'Error: not run'
        bad = [l for l in text.splitlines() if ('rror' in l or 'arning' in l) and not l.rstrip().endswith('None')]
        print(f'{log}: ' + ('; '.join(bad) or 'no errors, no warnings'))
    if not (OBJ / 'LINK.OK').exists(): sys.exit('TLINK failed')
    if not (OBJ / 'TAIL.OK').exists(): sys.exit('CRCTAIL failed')
    print(f'TLINK output {(OBJ / "LINKED.DLL").stat().st_size} bytes  '
          f'sha256 {sha256((OBJ / "LINKED.DLL").read_bytes()).hexdigest()}')
    shutil.copyfile(OBJ / 'HVSGD.DLL', out)
    same = cmp(out, HERE / 'ref/HVSGD.DLL', shallow=False)
    print(f'HVSGD.DLL {out.stat().st_size} bytes  sha256 {sha256(out.read_bytes()).hexdigest()}')
    print('byte-identical to the reference' if same else 'DIFFERS from the reference (see compare.py)')
    return 0 if same else 1


if __name__ == '__main__':
    sys.exit(main())
