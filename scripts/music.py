"""Pack twelve existing OGG tracks, preserving their bytes and a-l order.

Run python scripts/music.py path/to/ogg-directory
"""
from pathlib import Path
import struct
import sys


def pack_music(tracks):
    if len(tracks) != 12 or any(data[:4] != b'OggS' for data in tracks):
        raise ValueError('Expected twelve OGG tracks')
    offset = 12 + 8 * len(tracks)
    table = bytearray(b'PSMP' + struct.pack('<II', 1, len(tracks)))
    for data in tracks:
        table.extend(struct.pack('<II', offset, len(data)))
        offset += len(data)
    return bytes(table) + b''.join(tracks)


if __name__ == '__main__':
    source = Path(sys.argv[1])
    tracks = [(source / f'audio{letter}.ogg').read_bytes() for letter in 'abcdefghijkl']
    output = Path(__file__).resolve().parents[1] / 'web' / 'music.bin'
    output.write_bytes(pack_music(tracks))
    print(f'Packed {len(tracks)} tracks into {output.name} ({output.stat().st_size} bytes)')
