"""One line for heavy work. Can also run on its own as bin/heavy.py in a shared folder."""
import contextlib
import errno
import os
from pathlib import Path
import subprocess
import sys
import time

if os.name == 'nt':
    import msvcrt
else:
    import fcntl
    import signal

SHORT_SECONDS = 120


def lock(path):
    handle = path.open('a+b')
    try:
        if os.name == 'nt':
            handle.seek(0)
            msvcrt.locking(handle.fileno(), msvcrt.LK_NBLCK, 1)
        else:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
    except OSError as error:
        handle.close()
        if error.errno not in (errno.EACCES, errno.EAGAIN, errno.EDEADLK):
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


@contextlib.contextmanager
def place(folder, count, message):
    """Only the first live ticket may take a place. A crash releases either lock."""
    folder.mkdir(parents=True, exist_ok=True)
    with contextlib.ExitStack() as waiting:
        ticket = None
        position = None
        while True:
            with turn(folder):
                line = []
                for path in folder.glob('wait-*'):
                    if path == ticket or not path.name[5:].isdecimal():
                        continue
                    stale = lock(path)
                    if stale:
                        stale.close()
                        path.unlink()
                    else:
                        line.append(int(path.name[5:]))
                if ticket is None:
                    number = max(line, default=0) + 1
                    ticket = folder / f'wait-{number}'
                    waiting.enter_context(lock(ticket))
                ahead = sum(other < number for other in line)
                if not ahead:
                    for index in range(1, count + 1):
                        slot = lock(folder / str(index))
                        if slot:
                            waiting.close()
                            ticket.unlink()
                            break
                    if slot:
                        break
            if position != ahead:
                print(f'{message} Ticket {number}, {ahead} ahead.', flush=True)
                position = ahead
            time.sleep(0.2)
    with slot:
        yield


def priority(action, args):
    """Set priority in the command line process. Its children inherit it."""
    if action == 'heavy' and args[:1] != ['--short'] and any(Path(arg).name == 'reclaim.py' for arg in args[:2]):
        return  # the inner command knows whether it measures the picture
    if os.name == 'nt':
        import ctypes
        kind = subprocess.NORMAL_PRIORITY_CLASS if action == 'cost' else subprocess.BELOW_NORMAL_PRIORITY_CLASS
        if not ctypes.windll.kernel32.SetPriorityClass(ctypes.c_void_p(-1), kind):
            raise ctypes.WinError()
    elif action != 'cost':
        os.nice(max(0, 5 - os.nice(0)))


@contextlib.contextmanager
def heavy(home, short=False):
    if 'RECLAIM_PLACE' in os.environ:
        yield
        return
    with look(home) if short else place(home / 'slots', 3, 'Waiting for one of three heavy jobs to finish.'):
        os.environ['RECLAIM_PLACE'] = 'short' if short else 'taken'
        try:
            yield
        finally:
            del os.environ['RECLAIM_PLACE']


def look(home):
    return place(home / 'looks', 1, 'Waiting for a short look or picture timing to finish.')


def command(home, args):
    short = args[:1] == ['--short']
    if short:
        args = args[1:]
    if not args:
        sys.exit('Give the command to run after heavy or heavy --short.')
    program, *rest = args
    if program in ('python', 'python3'):
        program = sys.executable
    elif program == 'blender' and os.environ.get('BLENDER'):
        program = os.environ['BLENDER']
    elif os.name == 'nt':
        program = os.path.normpath(program)
    with heavy(home, short):
        if not short:
            return subprocess.run([program, *rest]).returncode
        return brief([program, *rest])


def brief(args):
    """Time out the whole tree, even when the command is a script."""
    with subprocess.Popen(args, start_new_session=os.name != 'nt') as job:
        try:
            return job.wait(timeout=SHORT_SECONDS)
        except subprocess.TimeoutExpired:
            print('Stopped the short look after two minutes. Use heavy for longer work.', file=sys.stderr)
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
