"""The firmware's run-length image format (runs.h), shared by spritegen.py and packimages.py.

An image is a row-major sequence of pixels, each one of three kinds:
0 = transparent (leaves the frame alone), 1 = white, 2 = black. Equal pixels
form runs, which continue across row ends. The stream is:

    byte 0       the first run's kind
    then a run per code, 1 to 3 bytes:
      bit 7      the run's kind, relative to the one before: 0 = (prev + 1) % 3,
                 1 = (prev + 2) % 3 (two runs in a row never share a kind; the
                 first run's bit 7 is ignored)
      bits 0-6   v: 0..119   length v + 1
                    120..126 length 121 + ((v - 120) << 8 | next byte)   (up to 1912)
                    127      length 1 + (next two bytes, big-endian)      (up to 65536)

The character heads come out at about a quarter of their two-plane size, and
the decoder draws straight from the stream: a run becomes one rectangle.
"""


def encode(pixels):
    """pixels: a flat list of kinds (0, 1, 2). Returns the stream as bytes."""
    runs = []
    i = 0
    while i < len(pixels):
        j = i
        while j < len(pixels) and pixels[j] == pixels[i]:
            j += 1
        runs.append((pixels[i], j - i))
        i = j
    if not runs:
        return bytes([0])
    out = bytearray([runs[0][0]])
    prev = None
    for kind, n in runs:
        if n > 65536:
            raise ValueError('run longer than 65536 pixels')
        rel = 0 if prev is None or kind == (prev + 1) % 3 else 1
        if n <= 120:
            out.append(rel << 7 | (n - 1))
        elif n <= 1912:
            m = n - 121
            out += bytes([rel << 7 | (120 + (m >> 8)), m & 0xFF])
        else:
            m = n - 1
            out += bytes([rel << 7 | 127, m >> 8, m & 0xFF])
        prev = kind
    return bytes(out)


def decode(data, count):
    """The flat list of kinds back from a stream (for checking)."""
    out = []
    kind = data[0]
    i, first = 1, True
    while len(out) < count:
        v = data[i]
        i += 1
        if not first:
            kind = (kind + 1 + (v >> 7)) % 3
        first = False
        v &= 0x7F
        if v < 120:
            n = v + 1
        elif v < 127:
            n = 121 + ((v - 120) << 8 | data[i])
            i += 1
        else:
            n = 1 + (data[i] << 8 | data[i + 1])
            i += 2
        out += [kind] * n
    if len(out) != count or i != len(data):
        raise ValueError('stream length mismatch')
    return out


def encode_checked(pixels):
    data = encode(pixels)
    if decode(data, len(pixels)) != list(pixels):
        raise ValueError('run encoding does not round-trip')
    return data


def c_array(name, data, static=True):
    lines = [f'{"static " if static else ""}const uint8_t {name}[] PROGMEM = {{ // {len(data)} bytes']
    for i in range(0, len(data), 24):
        lines.append('    ' + ', '.join(f'0x{b:02X}' for b in data[i:i + 24]) + ',')
    lines.append('};')
    return '\n'.join(lines)
