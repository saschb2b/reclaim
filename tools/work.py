"""Build and test in one checkout while others work beside it."""
import contextlib
import errno
import os
import time
from pathlib import Path

if os.name == 'nt':
    import msvcrt
else:
    import fcntl


@contextlib.contextmanager
def place(folder, count, message):
    """Keep one open file locked. Exiting, even after a crash, gives the place back."""
    folder.mkdir(parents=True, exist_ok=True)
    while True:
        for number in range(1, count + 1):
            with (folder / str(number)).open('a+b') as handle:
                try:
                    if os.name == 'nt':
                        handle.seek(0)
                        msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
                    else:
                        fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
                except OSError as error:
                    if error.errno not in (errno.EACCES, errno.EAGAIN, errno.EDEADLK):
                        raise
                    continue
                yield
                return
        if message:
            print(message, flush=True)
            message = None
        time.sleep(0.25)


def clean(root):
    """Remove only the linked engine tests in this checkout. Keep their objects and all pictures."""
    folder = root / '.build/check/engine'
    if not folder.is_dir():
        return
    if folder.resolve() != folder or not (folder / 'CTestTestfile.cmake').is_file():
        raise SystemExit('This is not a local engine build. Nothing was removed.')
    suffix = '.exe' if os.name == 'nt' else ''
    total = count = 0
    for source in (root / 'engine/tests').glob('*.cpp'):
        program = folder / ('test_' + source.stem + suffix)
        if program.is_file() and not program.is_symlink():
            total += program.stat().st_size
            program.unlink()
            count += 1
    if count:
        print(f'Removed {count} engine test programs ({total / 1024**2:.1f} MiB).', flush=True)
