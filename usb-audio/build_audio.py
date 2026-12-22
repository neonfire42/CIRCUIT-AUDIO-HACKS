"""Offline build. Never opens a MIDI port."""
import argparse
import hashlib
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parent
STOCK = 'bd2d294bafa88fdec7ae1f5fcaaa13158323969c5a40f83405a72e4ad329a0bd'
OPTIONS = {'A33': '--priority33', 'A34': '--reserve34', 'A35': '--margin35', 'A36': '--direct36'}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('stock', type=Path)
    parser.add_argument('--build', choices=OPTIONS, default='A33')
    parser.add_argument('--check-only', action='store_true')
    args = parser.parse_args()
    data = args.stock.read_bytes()
    if hashlib.sha256(data).hexdigest() != STOCK:
        parser.error('Expected the original Circuit Tracks 1.2.1 build 4486 SysEx')
    if not __debug__:
        parser.error('Enable Python assertions')
    sys.path.insert(0, str(ROOT/'work/a17'))
    from ch_tools import ct_fw
    with tempfile.TemporaryDirectory() as tmp:
        base = Path(tmp)
        for folder in ('work', 'template'):
            shutil.copytree(ROOT/folder, base/folder, ignore=shutil.ignore_patterns(
                '__pycache__', '*.syx', '*.bin'))
        (base/'outputs').mkdir()
        probe = base/'work/probe'
        probe.mkdir(exist_ok=True)
        for dest in (probe, base/'work/live/clock'):
            (dest/'Tracks4486-Stock.syx').write_bytes(data)
        (probe/'base.bin').write_bytes(ct_fw.decode(data)['image'])
        def run(*cmd):
            subprocess.run(cmd, cwd=base, check=True)
        for test, flags in [('short_reply', []), ('pace30', ['-DAUDIO_PRIORITY33','-DAUDIO_YIELD32']), ('priority33', [])]:
            if test != 'short_reply' and args.build in ('A34','A35'):
                flags.append('-DAUDIO_RESERVE34')
                if args.build == 'A35':
                    flags.append('-DAUDIO_MARGIN35')
            run('clang','-O2','-Werror',*flags,f'work/a17/{test}_test.c','-o',str(base/test))
            run(str(base/test))
        if args.build == 'A36':
            run('clang','-O2','-Werror','-fsanitize=undefined','work/a17/direct36_test.c','-o',str(base/'direct36'))
            run(str(base/'direct36'))
        run(sys.executable,'-B','work/a17/burst_test.py')
        run(sys.executable,'-B','work/a17/build.py',OPTIONS[args.build])
        if not args.check_only:
            output = ROOT/'dist'/args.build
            if output.exists():
                parser.error(f'Move existing output before rebuilding {output}')
            shutil.copytree(base/'outputs'/f'Tracks4486-Audio-{args.build}',output)
            print('Local results in',output)

if __name__ == '__main__':
    main()
