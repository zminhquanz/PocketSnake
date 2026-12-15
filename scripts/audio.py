"""Run python scripts/audio.py path/to/Snake+Rewind_1.1.0.1_APKPure.apk
Rebuilds web/audio.bin and web/audio[a-l].ogg from the supplied archive.
Only Python 3's standard library is needed. No APK code is loaded.
"""
import hashlib
from pathlib import Path
import struct
import sys
import zipfile

APK_SHA256 = '26e5d4fa862fa147b90d87b1538c95f5874ad8c72a85941b841e2e2ce0e7bd94'
ROOT = 'assets/Android/Assets/Content/Sounds/'
WEB = Path(__file__).resolve().parents[1] / 'web'


def effect(data):
    # The pinned XNBs have a single reader, no shared resources and WAVEFORMATEX.
    reader = b'Microsoft.Xna.Framework.Content.SoundEffectReader'
    if (data[:6] != b'XNBm\x05\0' or struct.unpack_from('<I', data, 6)[0] != len(data)
            or data[10:67] != b'\x01\x31' + reader + bytes(5) + b'\x01'
            or struct.unpack_from('<I', data, 67)[0] != 18):
        raise ValueError('Unexpected XNB header')
    tag, ch, rate, speed, align, bits, extra, size = struct.unpack_from('<HHIIHHHI', data, 71)
    pcm = data[93:-12]  # omit loop start, loop length and duration
    if (tag != 1 or ch not in (1, 2) or rate not in (22050, 24000, 44100, 48000)
            or speed != rate * align or align != ch * 2 or bits != 16 or extra
            or len(pcm) != size or size % align):
        raise ValueError('Unexpected PCM format')
    # Each record is rate, channels, frame count (u32 LE), then interleaved s16 LE.
    return struct.pack('<III', rate, ch, size // align) + pcm


def vorbis_info(data):
    # Single-stream Vorbis identification packet and final Ogg page granule.
    if data[28:35] != b'\x01vorbis':
        raise ValueError('Expected Vorbis')
    channels, rate = struct.unpack_from('<BI', data, 39)
    pos = 0
    while pos < len(data):
        if data[pos:pos+4] != b'OggS':
            raise ValueError('Bad Ogg page')
        last = pos
        count = data[pos+26]
        pos += 27 + count + sum(data[pos+27:pos+27+count])
    if pos != len(data) or not data[last+5] & 4 or (channels, rate) != (2, 44100):
        raise ValueError('Unexpected music format')
    return rate, channels, struct.unpack_from('<Q', data, last+6)[0]


def main(path):
    with open(path, 'rb') as source:
        if hashlib.sha256(source.read()).hexdigest() != APK_SHA256:
            raise ValueError('Expected Snake Rewind 1.1.0.1 APKPure archive')
        with zipfile.ZipFile(source) as apk:
            files = sorted(f for f in apk.namelist() if f.startswith(ROOT))
            effects = [f for f in files if f.endswith('.xnb')]
            music = [f for f in files if f.endswith('.ogg')]
            if (len(effects), len(music)) != (47, 12):
                raise ValueError('Unexpected audio inventory')
            bank = bytearray()
            rows = ['kind,id,name,file,rate_hz,channels,seconds']
            for i, name in enumerate(effects, 1):
                record = effect(apk.read(name))
                bank.extend(record)
                rate, ch, frames = struct.unpack_from('<III', record)
                rows.append(f'SFX,{i},{Path(name).stem},audio.bin,{rate},{ch},{frames/rate:.3f}')
            (WEB / 'audio.bin').write_bytes(bank)
            # Alphabetic aliases also work with the development server's filename filter.
            for i, name in enumerate(music, 1):
                out = WEB / ('audio' + chr(96 + i) + '.ogg')
                data = apk.read(name)
                rate, ch, frames = vorbis_info(data)
                out.write_bytes(data)
                rows.append(f'Music,{i},{Path(name).stem},{out.name},{rate},{ch},{frames/rate:.3f}')
            manifest = '\n'.join(rows) + '\n'
            Path(__file__).with_suffix('.csv').write_bytes(manifest.encode('ascii'))
            print(manifest, end='')


if __name__ == '__main__':
    main(sys.argv[1])
