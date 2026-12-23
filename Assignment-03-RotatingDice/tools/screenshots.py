"""Assemble lossless PNGs from top-down smoke-test readbacks, without scaling."""
from pathlib import Path
import struct
import zlib


def read(name):
    phase = 'phase2' if name.startswith(('rotation', 'zoom')) else 'phase1'
    data = Path('build', phase, name + '.ppm').read_bytes()
    magic, size, maximum, rgb = data.split(b'\n', 3)
    w, h = map(int, size.split())
    assert magic == b'P6' and maximum == b'255' and len(rgb) == w*h*3
    return [rgb[i:i+w*3] for i in range(0, len(rgb), w*3)]


def chunk(tag, data):
    return struct.pack('>I', len(data)) + tag + data + struct.pack('>I', zlib.crc32(tag+data))


def save(name, rows):
    w, h = len(rows[0])//3, len(rows)
    assert all(len(row) == w*3 for row in rows)
    header = struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0)
    pixels = b''.join(b'\0'+row for row in rows)
    path = Path('media/screenshots', name+'.png')
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', header)
                     + chunk(b'IDAT', zlib.compress(pixels, 9)) + chunk(b'IEND', b''))
    print(path, w, h, path.stat().st_size)


def sheet(names, columns, side):
    # Crop only background around the centered die.
    tiles = []
    for name in names:
        rows = read(name)
        y = (len(rows)-side)//2
        x = (len(rows[0])-side*3)//2
        tiles.append([row[x:x+side*3] for row in rows[y:y+side]])
    return [b''.join(line) for i in range(0, len(tiles), columns)
            for line in zip(*tiles[i:i+columns])]


save('01-default-presentation', read('default'))
save('02-alternate-orientation', read('alternate'))
save('03-all-six-faces', sheet([f'face-{i}' for i in range(1, 7)], 3, 560))
save('04-animated-orientations', sheet([f'rotation-{t:04}ms'
                                       for t in (0, 500, 1000, 2000, 4000, 8000, 12000, 16000)], 4, 400))
save('05-zoom-comparison', sheet([f'zoom-{level}-1280x720-0'
                                  for level in ('near', 'default', 'far')], 3, 540))
landscape = read('resize-800x600')
portrait = read('resize-600x900')
padding = [landscape[0]]*150
save('06-responsive-framing', [a + bytes([225])*6 + b
                               for a, b in zip(padding+landscape+padding, portrait)])
