"""The PlayStation's ADPCM samples as WAV files, and back byte for byte.

A block is 16 bytes: the shift and filter, the flags (1: the last, 2: loops,
4: the loop's start), 28 samples of 4 bits.  A WAV made here has a `vagh`
chunk beside its samples: each block's first two bytes, and the blocks whose
bits the samples alone don't tell (where the decoder clamps, more than one
gives the same sample).  With it, unchanged samples encode to the original's
bytes; a block that was changed, or a WAV without it (sound editors drop
it), is encoded anew, the shift and filter with the least error.

tools/src/vag.c does the work when it is built (build/tools/libvag.so, make
setup or selftest); the Python below does the same, far slower.
"""
import array
import ctypes
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LIB_PATH = os.path.join(ROOT, "build", "tools", "libvag.so")
F0 = (0, 60, 115, 98, 122) + (0,) * 11
F1 = (0, 0, -52, -55, -60) + (0,) * 11
SPB = 28  # samples a block

_lib = None
if os.path.exists(LIB_PATH) and not os.environ.get("VAG_PY"):
    _lib = ctypes.CDLL(LIB_PATH)
    _lib.vag_decode.restype = None
    _lib.vag_decode.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_void_p, ctypes.c_void_p]
    _lib.vag_encode.restype = ctypes.c_size_t
    _lib.vag_encode.argtypes = [ctypes.c_char_p, ctypes.c_size_t, ctypes.c_char_p, ctypes.c_char_p, ctypes.c_void_p]


def _sample(nibble, head, s1, s2):
    shift, f = head & 15, head >> 4
    v = ((nibble ^ 8) - 8 << 12) >> (9 if shift > 12 else shift)
    return max(-0x8000, min(0x7FFF, v + (s1 * F0[f] + s2 * F1[f] + 32 >> 6)))


def decode(data):
    """Samples (native 16-bit, an array) of whole blocks, played from silence."""
    assert len(data) % 16 == 0, "not whole ADPCM blocks"
    n = len(data) // 16
    if _lib:
        out = array.array("h", bytes(n * SPB * 2))
        _lib.vag_decode(bytes(data), n, out.buffer_info()[0], (ctypes.c_int32 * 2)())
        return out
    out = array.array("h")
    s1 = s2 = 0
    for b in range(0, len(data), 16):
        for i in range(SPB):
            s1, s2 = _sample(data[b + 2 + i // 2] >> (i & 1) * 4 & 15, data[b], s1, s2), s1
            out.append(s1)
    return out


def _encode_block(samples, head, s1, s2):
    out, error = bytearray(14), 0
    for i, want in enumerate(samples):
        least = None
        for n in range(16):
            v = _sample(n, head, s1, s2)
            if least is None or (v - want) ** 2 < least:
                least, best, bestv = (v - want) ** 2, n, v
        out[i // 2] |= best << (i & 1) * 4
        error += least
        s1, s2 = bestv, s1
    return error, bytes(out), s1, s2


def encode(samples, heads):
    """Blocks of the samples (an array; whole blocks of them), as `heads` says
    where that is exact."""
    n = len(samples) // SPB
    assert len(samples) == n * SPB and len(heads) == n * 2
    if _lib:
        out = ctypes.create_string_buffer(n * 16)
        _lib.vag_encode(samples.tobytes(), n, ctypes.create_string_buffer(bytes(heads), n * 2 + 1), out,
                        (ctypes.c_int32 * 2)())
        return out.raw
    out = bytearray()
    s1 = s2 = 0
    for b in range(n):
        block, head = samples[b * SPB:(b + 1) * SPB], heads[b * 2]
        got = _encode_block(block, head, s1, s2)
        if got[0]:
            head = min((f << 4 | s for f in range(5) for s in range(13)),
                       key=lambda h: _encode_block(block, h, s1, s2)[0])
            got = _encode_block(block, head, s1, s2)
        out += bytes((head, heads[b * 2 + 1])) + got[1]
        s1, s2 = got[2:]
    return bytes(out)


def _native(a):
    if sys.byteorder == "big":
        a = array.array("h", a)
        a.byteswap()
    return a


def to_wav(channels, rate):
    """A WAV of one or two channels' ADPCM (as long as each other)."""
    pcm, notes = [], b""
    for data in channels:
        samples = decode(data)
        heads = b"".join(data[i:i + 2] for i in range(0, len(data), 16))
        again = encode(samples, heads)
        fixes = [i // 16 for i in range(0, len(data), 16) if again[i:i + 16] != data[i:i + 16]]
        notes += struct.pack("<II", len(heads) // 2, len(fixes)) + heads
        notes += b"".join(struct.pack("<I", b) + data[b * 16:b * 16 + 16] for b in fixes)
        pcm.append(samples)
    n = len(channels)
    if n == 1:
        body = pcm[0]
    else:
        body = array.array("h", bytes(len(pcm[0]) * 4))
        body[0::2], body[1::2] = pcm
    body = _native(body).tobytes()

    def chunk(tag, data):
        return tag + struct.pack("<I", len(data)) + data + b"\0" * (len(data) & 1)

    out = b"WAVE" + chunk(b"fmt ", struct.pack("<HHIIHH", 1, n, rate, rate * n * 2, n * 2, 16))
    out += chunk(b"data", body) + chunk(b"vagh", notes)
    return chunk(b"RIFF", out)


def from_wav(wav):
    """The channels' ADPCM."""
    assert wav[:4] == b"RIFF" and wav[8:12] == b"WAVE", "not a WAV"
    parts, i = {}, 12
    while i + 8 <= len(wav):
        size, = struct.unpack_from("<I", wav, i + 4)
        parts.setdefault(wav[i:i + 4], wav[i + 8:i + 8 + size])
        i += 8 + size + (size & 1)
    fmt, n, _, _, _, bits = struct.unpack_from("<HHIIHH", parts[b"fmt "])
    assert (fmt == 1 or fmt == 0xFFFE) and bits == 16, "not a 16-bit PCM WAV"
    body = array.array("h")
    body.frombytes(parts[b"data"][:len(parts[b"data"]) // (2 * n) * 2 * n])
    body = _native(body)
    notes, at, out = parts.get(b"vagh", b""), 0, []
    for c in range(n):
        samples = body[c::n]
        samples.extend([0] * (-len(samples) % SPB))
        blocks = len(samples) // SPB
        heads, fixes = None, []
        if notes:
            count, k = struct.unpack_from("<II", notes, at)
            at += 8
            heads = notes[at:at + count * 2]
            at += count * 2
            fixes = [struct.unpack_from("<I16s", notes, at + j * 20) for j in range(k)]
            at += k * 20
        if heads is None or len(heads) != blocks * 2:
            # a new length: the last block says it is
            heads, fixes = bytes(blocks * 2 - 1) + b"\1", []
        data = bytearray(encode(samples, heads))
        for b, block in fixes:
            old = bytes(data[b * 16:b * 16 + 16])
            data[b * 16:b * 16 + 16] = block
            if old[0] != block[0]:
                data[b * 16:b * 16 + 16] = old  # (changed since)
        if fixes and decode(data) != decode(encode(samples, heads)):
            data = bytearray(encode(samples, heads))
        out.append(bytes(data))
    return out


def selftest():
    import random
    rnd = random.Random(3)
    data = bytearray()
    for i in range(200):
        data += bytes((rnd.randrange(5) << 4 | rnd.randrange(16), rnd.choice((0, 0, 1, 3)))) + rnd.randbytes(14)
    for chans in ([bytes(data)], [bytes(data), bytes(data[::-1][:3200])]):
        if len(chans) == 2:  # any bytes at all, as the discs have after a sound's end
            chans[1] = bytes(rnd.randbytes(3200))
        assert from_wav(to_wav(chans, 11025)) == chans, "a sound doesn't come back"
    if _lib:
        short = [bytes(data[:320])]
        assert to_wav(short, 11025) == _in_python(lambda: to_wav(short, 11025)), "the C and Python ADPCM differ"
    # an edited sound: near what it should be
    quiet = array.array("h", (int(3000 * ((i // 40) % 2 * 2 - 1)) for i in range(SPB * 50)))
    back = decode(encode(quiet, bytes(100)))
    assert sum(abs(a - b) for a, b in zip(quiet, back)) / len(quiet) < 400
    print("selftest: ADPCM sounds come back from WAV files" + (" (C and Python agree)" if _lib else " (Python only)"))


def _in_python(f):
    global _lib
    lib, _lib = _lib, None
    try:
        return f()
    finally:
        _lib = lib


if __name__ == "__main__":
    selftest()
