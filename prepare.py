"""Stage the inputs of the HVSGD.DLL (Global Destruction 1.02, The Major BBS 6 DOS) build in obj/.

The sources come from SRC/.  Compiler options are those of the Major BBS 6.2 SDK's MAKDLL.CFG, link options those of
its CTDLL.BAT.  Every other input is a genuine vendor file that DOS reads from the build kit (K:, see dos.py).
"""
import re, shutil
from pathlib import Path

HERE = Path(__file__).resolve().parent
SRC, OBJ = HERE / 'SRC', HERE / 'obj'
# the original link order, read from its segments: one object per code/data segment pair
OBJECTS = 'HVSGD PROKEY PLAYERS MSGFILE MAPP BTFILE SETJMP HVSDBG HYPER'.split()
LIBRARY = ['HVSDBG', 'HYPER']                            # the last two reach TLINK as a library, HVS.LIB
ASSEMBLED = ['SETJMP']                                   # sources that are assembler files
# BCC -S output + assembler routines (file, function it goes before), then TASM
MERGED = {'HYPER': [('HSJUMP', '@FindActdet$qv')],
          'PROKEY': [('PKMARK1', '@DigitSum$qnuc'), ('PKMARK2', '@CheckReg$qnuc')]}
# BCC wrote these objects itself in the original: TASM leaves their far calls to TLINK (nosmart), and fixorder.py puts
# their fixups in BCC's order
BCC_LAYOUT = ['PROKEY']
CFG = ['-2 -P-c -d -mh! -h -Tt', '-O -DTSC_C -DPHARLAP -K -c', '-O -Ob -Oe -Os -k- -Ol -Op',
       '-weas -wpin -wamb -wamp -wdef -wnod -w-pro', '-wstv -wuse -wcln -wsig -wucp -g255',
       r'-I.;K:\BBSV6\SRC;K:\BC31\INCLUDE;K:\RUN286\INC']
START = r'K:\RUN286\BC3\LIB\C0PHDLL'
MSGFILE = 'HVSGD.MSG'                                    # the release's message file: BBSMSX makes HVSGD.H of it
LIBS = [r'K:\RUN286\BC3\LIB\PHAPI', r'K:\BBSV6\DLIB\GALIMP', r'K:\BBSV6\DLIB\GSBLIMP', r'K:\RUN286\BC3\LIB\BCH286',
        # last: with a library of ordinary objects behind the others TLINK 5.1 follows the DOSSEG record of C0PHDLL and
        # starts segment 1 with 16 zero bytes, as in the original; with HVSDBG and HYPER linked by name it does not
        'HVS']


def put(name, lines, where=OBJ):
    (where / name).write_bytes(('\r\n'.join(lines) + '\r\n').encode('ascii'))


def merge(name, where=OBJ, src=SRC):
    """Put the assembler routines of MERGED[name] into BCC's assembler output <name>.ASM.

    BCC declares a routine that the C++ code calls as an external far one; that line goes, since the module now
    defines the routine itself.
    """
    text = (where / f'{name}.ASM').read_text('latin1').replace('\r\n', '\n')
    for part, before in MERGED[name]:
        routine = (src / f'{part}.ASM').read_text('ascii').replace('\r\n', '\n')
        label = re.search(r'^(\w+)\s+proc\s+far', routine, re.M)[1]
        text = re.sub(rf'^\s*extrn\s+{label}:far\s*?\n', '', text, flags=re.M)
        spot = re.search(rf'^\s*assume[^\n]*\n{re.escape(before)}\s+proc\s+far', text, re.M)
        assert spot, (name, before)
        text = text[:spot.start()] + '\n' + routine + '\n' + text[spot.start():]
    if name in BCC_LAYOUT: text = '\tnosmart\n' + text
    (where / f'{name}.ASM').write_bytes(text.replace('\n', '\r\n').encode('latin1'))


def main():
    """Fill obj/: sources with DOS line ends, the release's HVSGD.MSG, option files and the three batch files."""
    for f in SRC.iterdir(): (OBJ / f.name.upper()).write_bytes(f.read_bytes().replace(b'\n', b'\r\n'))
    shutil.copyfile(HERE / 'ref' / MSGFILE, OBJ / MSGFILE)
    put('CC.CFG', CFG)
    named = [o for o in OBJECTS if o not in LIBRARY]
    put('BUILD.LNK', [START + ' +'] + [o + ' +' for o in named[:-1]] + [
        named[-1], 'HVSGD.DLL', 'HVSGD.MAP', ' '.join(LIBS) + ' /Twd /s /n', 'HVSGD.DEF'])
    compiled = [o for o in OBJECTS if o not in ASSEMBLED]
    ext = lambda o: 'C' if (SRC / f'{o}.C').exists() else 'CPP'
    put('COMPILE.BAT', ['@echo off', r'path k:\bc31\bin', r'k:\bbsv6\bbsmsx HVSGD > MSX.LOG'] +
        [f'bcc +CC.CFG {"-S " if o in MERGED else ""}{o}.{ext(o)} > {o}.LOG' for o in compiled] +
        [r'bcc -mh -LK:\BC31\LIB -IK:\BC31\INCLUDE CRCTAIL.C > CRCTAIL.LOG', 'exit'])
    put('ASSEMBLE.BAT', ['@echo off', r'path k:\bc31\bin'] +
        [f'tasm /ml {o}.ASM >> TASM.LOG' for o in ASSEMBLED + list(MERGED)] + ['exit'])
    put('LINK.BAT', ['@echo off', r'path k:\bc31\bin',
         'tlib HVS.LIB ' + ' '.join('+' + o for o in LIBRARY) + ' > TLIB.LOG', 'tlink @BUILD.LNK > LINK.LOG', 'if errorlevel 1 goto done',
         'echo ok > LINK.OK', 'copy HVSGD.DLL LINKED.DLL > nul',
         # the publisher's check value: CRCTAIL.C appends the CRC-16/ARC of the file TLINK just wrote
         'CRCTAIL HVSGD.DLL > TAIL.LOG', 'if errorlevel 1 goto done', 'echo ok > TAIL.OK', ':done', 'exit'])


if __name__ == '__main__':
    main()
