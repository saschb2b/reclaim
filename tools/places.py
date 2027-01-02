"""One line for heavy work. Can also run on its own as bin/heavy.py in a shared folder."""
import contextlib
import errno
import os
from pathlib import Path
import subprocess
import sys
import time

if os.name == 'nt':
    import ctypes
    from ctypes import wintypes
    import msvcrt

    class Overlapped(ctypes.Structure):
        _fields_ = [('internal', ctypes.c_void_p), ('high', ctypes.c_void_p), ('offset', wintypes.DWORD),
                    ('offset_high', wintypes.DWORD), ('event', wintypes.HANDLE)]

    lock_file = ctypes.WinDLL('kernel32', use_last_error=True).LockFileEx
    lock_file.argtypes = [wintypes.HANDLE, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD, wintypes.DWORD,
                          ctypes.POINTER(Overlapped)]
    lock_file.restype = wintypes.BOOL
else:
    import fcntl
    import signal

SHORT_SECONDS = 120
TIME_SECONDS = 180
LOOKS = 4
SPARE_GIB = 6


def free_memory():
    """Bytes of physical memory available without swapping, where the system reports it."""
    if os.name == 'nt':
        class Status(ctypes.Structure):
            _fields_ = [('length', wintypes.DWORD), ('load', wintypes.DWORD), ('total', ctypes.c_uint64),
                        ('available', ctypes.c_uint64), ('other', ctypes.c_uint64 * 5)]

        status = Status(ctypes.sizeof(Status))
        if ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)):
            return status.available
    elif sys.platform.startswith('linux'):
        try:
            for line in Path('/proc/meminfo').read_text().splitlines():
                if line.startswith('MemAvailable:'):
                    return int(line.split()[1]) * 1024
        except (OSError, ValueError, IndexError):
            pass
    return None


def lock(path, shared=False):
    handle = path.open('a+b')
    try:
        if os.name == 'nt':
            # Fail immediately (1). Without the exclusive flag (2), pictures share the first byte.
            if not lock_file(msvcrt.get_osfhandle(handle.fileno()), 1 if shared else 3, 0, 1, 0, ctypes.byref(Overlapped())):
                raise ctypes.WinError(ctypes.get_last_error())
        else:
            fcntl.flock(handle, (fcntl.LOCK_SH if shared else fcntl.LOCK_EX) | fcntl.LOCK_NB)
    except OSError as error:
        handle.close()
        busy = error.winerror == 33 if os.name == 'nt' else error.errno in (errno.EAGAIN, errno.EWOULDBLOCK, errno.EACCES)
        if not busy:
            raise
        return None
    return handle


def turn(folder):
    # Only handing out tickets and claiming places need this lock. Nobody waits in line holding it.
    while True:
        handle = lock(folder / 'turn')
        if handle:
            return handle
        time.sleep(0.01)


def low_memory(folder, count, index):
    # We hold the first free slot and the turn lock. Slot one may have finished before slot two.
    available = free_memory()
    if available is None or available >= SPARE_GIB * 2**30:
        return None
    for other in range(1, count + 1):
        if other != index:
            handle = lock(folder / str(other))
            if not handle:
                return available
            handle.close()
    return None  # The first job always gets in.


@contextlib.contextmanager
def place(folder, count, message, shared=False, first=False, memory=False):
    """Only the first live ticket may take a place. A crash releases either lock."""
    folder.mkdir(parents=True, exist_ok=True)
    with contextlib.ExitStack() as held, contextlib.ExitStack() as waiting:
        ticket = None
        position = None
        while True:
            with turn(folder):
                line = []
                for path in folder.glob('wait-*'):
                    if path == ticket or not path.name[5:].removeprefix('-').isdecimal():
                        continue
                    stale = lock(path)
                    if stale:
                        stale.close()
                        path.unlink()
                    else:
                        line.append(int(path.name[5:]))
                if ticket is None:
                    number = min(line, default=1) - 1 if first else max(line, default=0) + 1
                    ticket = folder / f'wait-{number}'
                    waiting.enter_context(lock(ticket))
                ahead = sum(other < number for other in line)
                low = None
                if not ahead:
                    # Older checkouts and timings lock 1 alone. Pictures share it and each take one numbered place.
                    gate = lock(folder / '1', shared=True) if shared else None
                    if not shared or gate:
                        if gate:
                            held.enter_context(gate)
                        for index in range(1, count + 1):
                            slot = lock(folder / (f'look-{index}' if shared else str(index)))
                            if slot:
                                held.enter_context(slot)
                                break
                        if slot and memory:
                            low = low_memory(folder, count, index)
                        if slot and low is None:
                            waiting.close()
                            ticket.unlink()
                            break
                        held.close()
            reason = (ahead, low is not None)
            if position != reason:
                notice = message if low is None else f'Waiting for {SPARE_GIB} GiB of free memory. {low / 2**30:.2f} GiB free.'
                print(f'{notice} Ticket {number}, {ahead} ahead.', flush=True)
                position = reason
            time.sleep(0.2)
        yield


def priority(action, args):
    """Set priority in the command line process. Its children inherit it."""
    if action == 'heavy' and args[:1] != ['--short'] and any(Path(arg).name == 'reclaim.py' for arg in args[:2]):
        return  # the inner command knows whether it measures the picture
    if os.name == 'nt':
        import ctypes
        kind = subprocess.NORMAL_PRIORITY_CLASS if action in ('cost', 'time') else subprocess.BELOW_NORMAL_PRIORITY_CLASS
        if not ctypes.windll.kernel32.SetPriorityClass(ctypes.c_void_p(-1), kind):
            raise ctypes.WinError()
    elif action not in ('cost', 'time'):
        os.nice(max(0, 5 - os.nice(0)))


@contextlib.contextmanager
def heavy(home, short=False, first=False):
    if 'RECLAIM_PLACE' in os.environ or (short and 'RECLAIM_TIMING' in os.environ):
        yield
        return
    with look(home, first) if short else place(home / 'slots', 3, 'Waiting for one of three heavy jobs to finish.', memory=True):
        os.environ['RECLAIM_PLACE'] = 'short' if short else 'taken'
        try:
            yield
        finally:
            del os.environ['RECLAIM_PLACE']


def look(home, first=False):
    return place(home / 'looks', LOOKS, 'Waiting for a short look or picture timing to finish.', shared=True, first=first)


@contextlib.contextmanager
def timing(home):
    if os.environ.get('RECLAIM_PLACE') == 'short':
        sys.exit('Run a timing outside a short look.')
    if 'RECLAIM_TIMING' in os.environ:
        yield
        return
    with place(home / 'looks', 1, 'Waiting for the graphics card to be free for timing.'):
        os.environ['RECLAIM_TIMING'] = '1'
        try:
            yield
        finally:
            del os.environ['RECLAIM_TIMING']


def command(home, args, timed=False):
    short = not timed and args[:1] == ['--short']
    if short:
        args = args[1:]
    first = short and args[:1] == ['--first']
    if first:
        args = args[1:]
    if not args:
        sys.exit('Give the command to run after heavy, heavy --short or time.')
    program, *rest = args
    if program in ('python', 'python3'):
        program = sys.executable
    elif program == 'blender' and os.environ.get('BLENDER'):
        program = os.environ['BLENDER']
    elif os.name == 'nt':
        program = os.path.normpath(program)
    with timing(home) if timed else heavy(home, short, first):
        if timed:
            pair = 'Run one before and after pair per time command so others get a turn.'
            print('You have three minutes on the graphics card. ' + pair, file=sys.stderr, flush=True)
            return brief([program, *rest], TIME_SECONDS, 'Stopped the timing after three minutes. ' + pair)
        if short:
            return brief([program, *rest], SHORT_SECONDS, 'Stopped the short look after two minutes. Use heavy for longer work.')
        return subprocess.run([program, *rest]).returncode


def brief(args, seconds, message):
    """Time out the whole tree, even when the command is a script."""
    with subprocess.Popen(args, start_new_session=os.name != 'nt') as job:
        try:
            return job.wait(timeout=seconds)
        except subprocess.TimeoutExpired:
            print(message, file=sys.stderr)
            return 124
        finally:
            if job.poll() is None:
                if os.name == 'nt':
                    subprocess.run(['taskkill', '/pid', str(job.pid), '/t', '/f'], stdout=subprocess.DEVNULL)
                    job.kill()
                else:
                    with contextlib.suppress(ProcessLookupError):
                        os.killpg(job.pid, signal.SIGKILL)


if __name__ == '__main__':
    args = sys.argv[1:]
    priority('heavy', args)
    sys.exit(command(Path(os.environ.get('RECLAIM_HOME') or Path(__file__).resolve().parents[1]), args))
