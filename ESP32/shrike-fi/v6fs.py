#!/usr/bin/env python3
"""v6fs.py: minimal UNIX V6 file system reader/writer for RK05 images (512-byte blocks, small files).
  v6fs.py IMG ls [DIR]          list a directory
  v6fs.py IMG stat PATH         inode and block list
  v6fs.py IMG cat PATH          print a file
  v6fs.py IMG put HOSTFILE PATH write a (new or existing) small file (<= 8 blocks, 4 KB) into the image
"""
import struct, sys, time
B = 512
class FS:
    def __init__(s, path, rw=False):
        s.path = path; s.f = open(path, 'r+b' if rw else 'rb')
    def blk(s, n): s.f.seek(n * B); return bytearray(s.f.read(B))
    def wblk(s, n, d): assert len(d) == B; s.f.seek(n * B); s.f.write(d)
    def sb(s):
        d = s.blk(1); isize, fsize, nfree = struct.unpack_from('<HHH', d, 0)
        free = list(struct.unpack_from('<100H', d, 6)); ninode = struct.unpack_from('<H', d, 206)[0]
        return d, isize, fsize, nfree, free, ninode
    def iget(s, n):
        b, o = 2 + (n - 1) // 16, ((n - 1) % 16) * 32
        d = s.blk(b); mode, nlink, uid, gid, s0, s1 = struct.unpack_from('<HBBBBH', d, o)
        addr = list(struct.unpack_from('<8H', d, o + 8))
        return dict(mode=mode, nlink=nlink, uid=uid, gid=gid, size=(s0 << 16) | s1, addr=addr, raw=(b, o))
    def iput(s, n, ino):
        b, o = ino['raw']; d = s.blk(b)
        t = int(time.time()); tw = struct.pack('<HH', t >> 16, t & 0xffff)
        struct.pack_into('<HBBBBH8H', d, o, ino['mode'], ino['nlink'], ino['uid'], ino['gid'], ino['size'] >> 16, ino['size'] & 0xffff, *ino['addr'])
        d[o + 24:o + 28] = tw; d[o + 28:o + 32] = tw; s.wblk(b, d)
    def data(s, ino):
        assert not ino['mode'] & 0o10000, 'large files not supported'
        out = b''.join(bytes(s.blk(a)) for a in ino['addr'] if a)
        return out[:ino['size']]
    def dir(s, n):
        d = s.data(s.iget(n)); r = []
        for i in range(0, len(d), 16):
            ino = struct.unpack_from('<H', d, i)[0]; name = d[i + 2:i + 16].rstrip(b'\0').decode()
            r.append((ino, name, i))
        return r
    def namei(s, path):
        n = 1
        for part in [p for p in path.split('/') if p]:
            m = [i for i, nm, _ in s.dir(n) if i and nm == part]
            if not m: return None
            n = m[0]
        return n
    def alloc(s):
        d, isize, fsize, nfree, free, ninode = s.sb()
        nfree -= 1; b = free[nfree]
        if nfree == 0:   # refill from the chain block
            c = s.blk(b); nfree = struct.unpack_from('<H', c, 0)[0]; free = list(struct.unpack_from('<100H', c, 2))
        struct.pack_into('<H', d, 4, nfree); struct.pack_into('<100H', d, 6, *free); s.wblk(1, d)
        assert b, 'disk full'; s.wblk(b, bytearray(B)); return b
    def ialloc(s):
        d, isize, *_ = s.sb()
        for n in range(2, isize * 16 + 1):
            if not s.iget(n)['mode'] & 0o100000: return n
        raise SystemExit('no free inode')
    def put(s, hostfile, path):
        data = open(hostfile, 'rb').read(); assert len(data) <= 8 * B, 'small files only (<= 4 KB)'
        dirpath, name = path.rsplit('/', 1); dn = s.namei(dirpath or '/'); n = s.namei(path)
        if n is None:
            n = s.ialloc(); ents = s.dir(dn); slot = [o for i, nm, o in ents if i == 0]
            dino = s.iget(dn)
            off = slot[0] if slot else dino['size']
            bi, bo = off // B, off % B
            if dino['addr'][bi] == 0: dino['addr'][bi] = s.alloc()
            blk = s.blk(dino['addr'][bi]); struct.pack_into('<H14s', blk, bo, n, name.encode()); s.wblk(dino['addr'][bi], blk)
            if not slot: dino['size'] += 16
            s.iput(dn, dino)
            ino = s.iget(n); ino.update(mode=0o100644, nlink=1, uid=0, gid=0, addr=[0] * 8)
        else:
            ino = s.iget(n); assert not ino['mode'] & 0o10000
        for i in range((len(data) + B - 1) // B):
            if ino['addr'][i] == 0: ino['addr'][i] = s.alloc()
            s.wblk(ino['addr'][i], bytearray(data[i * B:(i + 1) * B].ljust(B, b'\0')))
        ino['size'] = len(data); s.iput(n, ino); return n
if __name__ == '__main__':
    img, cmd = sys.argv[1], sys.argv[2]; fs = FS(img, cmd == 'put')
    if cmd == 'ls':
        for i, nm, _ in fs.dir(fs.namei(sys.argv[3] if len(sys.argv) > 3 else '/')):
            if i: x = fs.iget(i); print(f'{i:5} {x["mode"]:07o} {x["size"]:7} {nm}')
    elif cmd == 'stat': n = fs.namei(sys.argv[3]); print(n, fs.iget(n))
    elif cmd == 'cat': sys.stdout.buffer.write(fs.data(fs.iget(fs.namei(sys.argv[3]))))
    elif cmd == 'put': print('inode', fs.put(sys.argv[3], sys.argv[4]))
