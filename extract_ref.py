"""Extract the reference HVSGD.DLL and HVSGD.MSG (Global Destruction 1.02, The Major BBS 6 DOS) into ref/.

The DLL is read for the comparison only.  HVSGD.MSG is the release's own message file; the SDK's BBSMSX makes the
message-number header HVSGD.H of it, as the publisher did.
"""
from hashlib import sha256
from pathlib import Path
from zipfile import ZipFile

HERE = Path(__file__).resolve().parent
RELEASE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/Global Destruction/'
               'Global Destruction 1.02 DOS.zip')
SHA = {'HVSGD.DLL': '05f6931e9edf6f4e2b7d4fc26fd6ba4b976237cac60fa9b7430aa4a7993de4dc',
       'HVSGD.MSG': '0e4fe08b9fe6db36e0f64d1810ea2d59c8fb7ac967150264d48231f4f5dc9edf'}


def main():
    (HERE / 'ref').mkdir(exist_ok=True)
    with ZipFile(RELEASE) as z:
        for name, sha in SHA.items():
            data = z.read(name)
            digest = sha256(data).hexdigest()
            assert digest == sha, f'{name} is {digest}'
            (HERE / 'ref' / name).write_bytes(data)


if __name__ == '__main__':
    main()
