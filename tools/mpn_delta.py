"""Small update for the launcher (MPVR_UPDATE_DELTA_1175): python mpn_delta.py OLD.apk NEW.apk OUT.mpnd. Unchanged zip entries are copied from the old APK, the rest is stored (gzip)."""
import gzip, hashlib, struct, sys, zipfile
def data(p):   # (name, crc, sizes) -> where the entry's bytes lie
    z = zipfile.ZipFile(p); f = open(p, 'rb'); o = []
    for i in z.infolist():
        f.seek(i.header_offset); h = f.read(30); a, b = struct.unpack('<HH', h[26:30]); o.append((i.filename, i.CRC, i.compress_size, i.file_size, i.compress_type, i.header_offset + 30 + a + b))
    return o
def make(old, new, out):
    A, B = open(old, 'rb').read(), open(new, 'rb').read(); oa = {}
    for n, c, cs, fs, t, off in data(old): oa[(c, cs, fs, t)] = off
    ops, pos = [], 0
    for n, c, cs, fs, t, off in sorted(data(new), key=lambda e: e[5]):
        q = oa.get((c, cs, fs, t))
        if q is None or cs < 64 or A[q:q + cs] != B[off:off + cs]: continue
        e = off + cs
        while off > pos and q > 0 and A[q - 1] == B[off - 1]: off -= 1; q -= 1
        if off > pos: ops.append((2, pos, off - pos))
        if ops and ops[-1][0] == 1 and ops[-1][1] + ops[-1][2] == q and off == pos: ops[-1] = (1, ops[-1][1], ops[-1][2] + e - off)
        else: ops.append((1, q, e - off))
        pos = e
    if pos < len(B): ops.append((2, pos, len(B) - pos))
    with open(out, 'wb') as raw, gzip.GzipFile('', 'wb', 9, raw, 0) as g:
        g.write(b'MPND1' + struct.pack('>qq', len(A), len(B)))
        for k, off, n in ops: g.write(struct.pack('>bqq', 1, off, n) if k == 1 else struct.pack('>bq', 2, n) + B[off:off + n])
        g.write(b'\0')
    r = open(out, 'rb').read(); return dict(size=len(r), sha256=hashlib.sha256(r).hexdigest(), new=hashlib.sha256(B).hexdigest(), ops=len(ops))
if __name__ == '__main__': print(make(*sys.argv[1:4]))
