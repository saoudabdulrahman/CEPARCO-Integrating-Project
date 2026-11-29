"""Verify Direct Packed-BMP AVX2 output against sequential C, planar AVX2, and guarded boundaries."""
import os
import struct
import subprocess
import sys
import tempfile
from test_grayscale import create_bmp
from test_planar import create_random_bmp

EDGE_PIXELS = [
    (0, 0, 0),
    (255, 255, 255),
    (255, 0, 0),
    (0, 255, 0),
    (0, 0, 255),
    (255, 255, 0),
    (255, 0, 255),
    (0, 255, 255),
    (250, 0, 0),
    (251, 1, 1),
    (252, 2, 2),
    (253, 3, 3),
    (0, 250, 0),
    (0, 0, 250),
    (125, 0, 0),
    (50, 0, 100),
    (150, 100, 50),
    (1, 1, 1),
    (254, 254, 254),
] + [(v, v, v) for v in range(256)]


def create_edge_bmp(path, width, signed_height):
    """Build a BMP with edge colors, rounding boundary cases, and non-zero 0x5A row padding."""
    height = abs(signed_height)
    stride = ((width * 3 + 3) // 4) * 4
    pixels = bytearray()
    for row in range(height):
        for col in range(width):
            pixels.extend(EDGE_PIXELS[(row * width + col) % len(EDGE_PIXELS)])
        pixels.extend(b'\x5A' * (stride - width * 3))
    header = bytearray(54)
    struct.pack_into('<2sIHHI', header, 0, b'BM', 54 + len(pixels), 0, 0, 54)
    struct.pack_into('<IiiHHIIiiII', header, 14, 40, width, signed_height,
                     1, 24, 0, len(pixels), 0, 0, 0, 0)
    with open(path, 'wb') as f:
        f.write(header)
        f.write(pixels)


def first_diff(expected, actual):
    idx = next((i for i, (a, b) in enumerate(zip(expected, actual)) if a != b), None)
    if idx is None:
        return min(len(expected), len(actual))
    return idx


def compare(program, folder, width, signed_height, builder):
    source = os.path.join(folder, 'input.bmp')
    seq_out = os.path.join(folder, 'seq.bmp')
    planar_out = os.path.join(folder, 'planar_avx2.bmp')
    packed_out = os.path.join(folder, 'packed_avx2.bmp')
    builder(source, width, signed_height)

    subprocess.run([program, source, seq_out], check=True, capture_output=True)
    subprocess.run([program, '--avx2', source, planar_out], check=True, capture_output=True)
    subprocess.run([program, '--packed-avx2', source, packed_out], check=True, capture_output=True)

    with open(source, 'rb') as f:
        original = f.read()
    with open(seq_out, 'rb') as f:
        seq = f.read()
    with open(planar_out, 'rb') as f:
        planar = f.read()
    with open(packed_out, 'rb') as f:
        packed = f.read()

    if packed != seq:
        idx = first_diff(seq, packed)
        raise AssertionError(
            f'SEQ MISMATCH: {width=} {signed_height=} at offset {idx}; '
            f'expected={seq[idx:idx+8].hex()} actual={packed[idx:idx+8].hex()}')
    if packed != planar:
        idx = first_diff(planar, packed)
        raise AssertionError(
            f'PLANAR AVX2 MISMATCH: {width=} {signed_height=} at offset {idx}; '
            f'expected={planar[idx:idx+8].hex()} actual={packed[idx:idx+8].hex()}')

    stride = ((width * 3 + 3) // 4) * 4
    pad = stride - width * 3
    if pad > 0:
        for row in range(abs(signed_height)):
            pad_start = 54 + row * stride + width * 3
            assert packed[pad_start:pad_start + pad] == original[pad_start:pad_start + pad], (
                f'Row padding modified at {width=} {signed_height=} {row=}')


def main():
    if len(sys.argv) != 2:
        print('Usage: python tests\\test_packed_gray.py grayscale.exe')
        return 1
    program = os.path.abspath(sys.argv[1])
    widths = (1, 2, 3, 7, 8, 9, 13, 15, 16, 17, 31, 32, 33, 65, 127, 128, 129, 257, 640, 641)
    cases = 0

    with tempfile.TemporaryDirectory() as folder:
        for width in widths:
            for height in (1, -1, 3, -3):
                compare(program, folder, width, height, create_bmp)
                cases += 1
        for i, width in enumerate(widths):
            for height in (5, -5):
                compare(program, folder, width, height,
                        lambda p, w, h, s=5000 + i: create_random_bmp(p, w, h, s))
                cases += 1
        for width in (1, 7, 8, 9, 15, 16, 17, 33):
            for height in (3, -3):
                compare(program, folder, width, height, create_edge_bmp)
                cases += 1
        for i, (width, height) in enumerate(((640, 480), (640, -480), (641, 479), (641, -479))):
            compare(program, folder, width, height,
                    lambda p, w, h, s=6000 + i: create_random_bmp(p, w, h, s))
            cases += 1

    guard = subprocess.run([program, '--packed-guard'], capture_output=True, text=True)
    if guard.returncode != 0 or 'PASS: packed 24-byte load and store at guarded page boundaries.' not in guard.stdout:
        raise AssertionError('Packed guard page test failed:\n' + guard.stdout + '\n' + guard.stderr)

    print(f'PASS: {cases} cases; direct packed-BMP AVX2 matches sequential C and planar AVX2 byte-for-byte, plus guarded read/write boundary check.')
    return 0


if __name__ == '__main__':
    sys.exit(main())
