"""Reads the released BlackJack 3.00 NT files straight from the vendor archive (never written to).

The module is in BLAKJACK.Z (InstallShield 3) of the zip file; tools/iszextract.py unpacks that."""
import subprocess, sys, tempfile, zipfile
from hashlib import sha256
from pathlib import Path

HERE = Path(__file__).resolve().parent
ARCHIVE = Path.home().joinpath('Claude/ibw/bbs/software/MAJORBBS-WORLDGROUP/2 Modules/Games/BlackJack/'
               'BlackJack 3.00 NT.zip')


def read(*names):
    with tempfile.TemporaryDirectory() as tmp:
        tmp = Path(tmp)
        with zipfile.ZipFile(ARCHIVE) as z: (tmp / 'BLAKJACK.Z').write_bytes(z.read('BLAKJACK.Z'))
        subprocess.run([sys.executable, '-I', str(HERE / 'tools/iszextract.py'), str(tmp / 'BLAKJACK.Z'),
                        str(tmp / 'x')], check=True, stdout=subprocess.DEVNULL)
        files = {p.name.upper(): p for p in (tmp / 'x').rglob('*') if p.is_file()}
        return [files[n].read_bytes() for n in names]


if __name__ == '__main__':
    for name in ('TTIBJ.DLL', 'TTIBJ.MSG'):
        data, = read(name)
        print(name, len(data), sha256(data).hexdigest())
