"""Look across the join beside Taper at the dry lake. See docs/TESTING.md for the shot."""
from statistics import mean, median
import struct
import subprocess
import sys


def check(path):
    with open(path, 'rb') as image:
        header = image.read(24)
    if len(header) != 24 or header[1:4] != b'PNG' or struct.unpack('>II', header[16:]) != (2560, 1440):
        sys.exit('Use the 2560 by 1440 PNG from docs/TESTING.md.')
    # At 2560 by 1440 the edge crosses x = 1309 to 1310. Start below her feet.
    # Take green as a measure of brightness in the blue light. Compare two pixels apart
    # so both columns of the slightly sloping join fall inside the same step.
    rgb = subprocess.check_output(['ffmpeg', '-v', 'error', '-i', path, '-vf', 'crop=30:232:1294:712',
                                  '-pix_fmt', 'rgb24', '-f', 'rawvideo', '-'])
    green = rgb[1::3]
    steps = [mean(abs(green[i] - green[i + 2]) for i in range(x, len(green), 30)) for x in range(6, 23)]
    across, usual = steps[8], median(steps)
    print(f'At the join {across:.2f} levels out of 255, nearby {usual:.2f}.')
    if usual == 0:
        sys.exit('No detail in the strip. Look at the picture.')
    if across > 2 * usual:
        sys.exit('The ground changes too sharply along the join.')


if __name__ == '__main__':
    if len(sys.argv) != 2:
        sys.exit('Give the picture of the dry lake from docs/TESTING.md.')
    check(sys.argv[1])
