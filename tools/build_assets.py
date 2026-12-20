#!/usr/bin/env python3
"""
Asset compiler for the PS1 port of sontungexpt/mario3.

Reads assets_src/src/settings (text scene/object definitions) and
assets_src/src/assets/textures (PNG sheets) and produces build/assets.bin:

  * every settings text file, under its normalized "src/settings/..." name
  * one 8bpp texture pack ("__pack__") holding all sprite rectangles referenced
    by the settings files, packed into 256x256 8bpp CLUT pages (255 usable
    texels per axis because PS1 UVs are 8-bit), with a per-texture rectangle
    lookup table (original rect -> page/u/v).
"""
import glob
import os
import re
import struct
from PIL import Image
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
SRC = os.path.join(ROOT, 'assets_src')
BUILD = os.path.join(ROOT, 'build')
USABLE = 255
PAGE_AREA_BUDGET = 56000


def norm(p):
    return p.replace('\\', '/')


def parse_textures():
    tex = {}
    path = os.path.join(SRC, 'src/settings/game-mario.txt')
    with open(path, encoding='utf-8-sig', errors='ignore') as f:
        sec = None
        for raw in f:
            line = raw.strip()
            if line.startswith('['):
                sec = line
                continue
            if not sec or 'TEXTURES' not in sec:
                continue
            if not line or line.startswith('#') or line.startswith('//'):
                continue
            parts = re.split(r'\s+', line)
            if len(parts) >= 2 and re.match(r'^-?\d+$', parts[0]):
                tid = int(parts[0])
                if tid >= 0:
                    tex[tid] = norm(parts[1])
    return tex


def parse_sprite_rects():
    rects = {}
    for f in glob.glob(os.path.join(SRC, 'src/settings/objects/**/*.txt'), recursive=True):
        sec = None
        with open(f, encoding='utf-8', errors='ignore') as fh:
            for raw in fh:
                line = raw.rstrip('\n').rstrip('\r')
                if line.startswith('['):
                    sec = line.strip()
                    continue
                if sec != '[SPRITES]':
                    continue
                t = line.strip()
                if not t or t.startswith('#') or t.startswith('//'):
                    continue
                tok = re.split(r'\s+', t)
                if len(tok) < 6:
                    continue
                try:
                    _id, l, tp, r, b, tid = map(int, tok[:6])
                except ValueError:
                    continue
                if l > r:
                    l, r = r, l
                if tp > b:
                    tp, b = b, tp
                rects.setdefault(tid, set()).add((l, tp, r, b))
    return rects


_img_cache = {}


def load_img(path):
    if path not in _img_cache:
        _img_cache[path] = np.array(Image.open(os.path.join(SRC, path)).convert('RGBA'))
    return _img_cache[path]


def clamp_rect(rect, W, H):
    l, t, r, b = rect
    l = max(0, min(W - 1, l))
    t = max(0, min(H - 1, t))
    b = max(t, min(H - 1, b))
    l = min(l, W - 1)
    # r is inclusive; allow r == W in the source data (author off-by-one)
    r = max(l, min(W - 1, r))
    return l, t, r, b


def build_pack(tex_map, rects_by_tex):
    # gather used textures with area
    used = []
    for tid, rects in rects_by_tex.items():
        if tid not in tex_map:
            continue
        path = tex_map[tid]
        arr = load_img(path)
        H, W = arr.shape[:2]
        items = []
        area = 0
        for rc in sorted(rects):
            l, t, r, b = clamp_rect(rc, W, H)
            w = r - l + 1
            h = b - t + 1
            if w <= 0 or h <= 0:
                continue
            if w > USABLE or h > USABLE:
                raise RuntimeError('rect too large %s %s' % (path, rc))
            items.append((rc, l, t, w, h))
            area += w * h
        if items:
            used.append((area, tid, path, items))
    used.sort(reverse=True)

    # ---- build page groups: keep exact palettes together when they fit ----
    def tex_pixels(path, items):
        arr = load_img(path)
        out = []
        for rc, l, t, w, h in items:
            crop = arr[t:t + h, l:l + w]
            vis = crop[:, :, 3] >= 128
            if vis.any():
                vc = crop[vis][:, :3]
                pk = ((vc[:, 0].astype(np.uint32) << 16) |
                      (vc[:, 1].astype(np.uint32) << 8) | vc[:, 2].astype(np.uint32))
                out.append(pk)
        if not out:
            return np.zeros((0,), dtype=np.uint32)
        return np.concatenate(out)

    groups = []
    for area, tid, path, items in used:
        pk = tex_pixels(path, items)
        packed = pk
        uniq, counts = np.unique(packed, return_counts=True)
        if len(uniq) <= 255:
            ucols = set((int(u) >> 16, (int(u) >> 8) & 255, int(u) & 255) for u in uniq)
            placed = False
            for g in groups:
                if g['quant']: continue
                if g['area'] + area <= PAGE_AREA_BUDGET and len(g['colors'] | ucols) <= 255:
                    g['area'] += area
                    g['colors'] |= ucols
                    g['texs'].append((tid, path, items))
                    placed = True
                    break
            if not placed:
                groups.append({'area': area, 'quant': False, 'colors': set(ucols), 'texs': [(tid, path, items)]})
        else:
            # dedicated quantized group for this texture
            samples = []
            for u, c in zip(uniq, counts):
                samples.extend([int(u)] * min(int(c), 16))
            cols = np.stack([(np.array(samples, dtype=np.uint32) >> 16) & 255,
                             (np.array(samples, dtype=np.uint32) >> 8) & 255,
                             np.array(samples, dtype=np.uint32) & 255], axis=1).astype(np.uint8)
            img = Image.fromarray(cols.reshape(1, -1, 3), 'RGB')
            q = img.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
            qpal = q.getpalette()[:255 * 3]
            pal_list = [(qpal[i * 3], qpal[i * 3 + 1], qpal[i * 3 + 2]) for i in range(255)]
            qidx = np.array(q).reshape(-1)
            pos = 0
            cmap = {}
            for u, c in zip(uniq, counts):
                cmap[(int(u) >> 16, (int(u) >> 8) & 255, int(u) & 255)] = int(qidx[pos]) + 1
                pos += min(int(c), 16)
            groups.append({'area': area, 'quant': True, 'pal_list': pal_list, 'cmap': cmap, 'colors': set(), 'texs': [(tid, path, items)]})

    pages = []
    tex_rects = {}
    for g in groups:
        if not g['quant']:
            pal_list = sorted(g['colors'])
            cmap = {c: i + 1 for i, c in enumerate(pal_list)}
        else:
            pal_list = g['pal_list']
            cmap = g['cmap']
        clut = [0] * 256
        for i in range(255):
            r, gg, b = pal_list[i] if i < len(pal_list) else (0, 0, 0)
            clut[i + 1] = 0x8000 | ((b >> 3) << 10) | ((gg >> 3) << 5) | (r >> 3)

        entries = []
        for tid, path, items in g['texs']:
            for rc, l, t, w, h in items:
                entries.append((tid, path, rc, l, t, w, h))
        entries.sort(key=lambda e: (-e[6], -e[5]))
        cur = None
        for e in entries:
            tid, path, rc, l, t, w, h = e
            if cur is None:
                cur = {'pm': np.zeros((256, 256), dtype=np.uint8), 'x': 0, 'y': 0, 'rowh': 0, 'clut': clut}
                pages.append(cur)
            if cur['x'] + w > USABLE:
                cur['x'] = 0
                cur['y'] += cur['rowh']
                cur['rowh'] = 0
            if cur['y'] + h > USABLE:
                cur = {'pm': np.zeros((256, 256), dtype=np.uint8), 'x': 0, 'y': 0, 'rowh': 0, 'clut': clut}
                pages.append(cur)
            px, py = cur['x'], cur['y']
            arr = load_img(path)
            crop = arr[t:t + h, l:l + w]
            vis = crop[:, :, 3] >= 128
            sub = np.zeros((h, w), dtype=np.uint8)
            if vis.any():
                vc = crop[vis][:, :3]
                pk = ((vc[:, 0].astype(np.uint32) << 16) | (vc[:, 1].astype(np.uint32) << 8) | vc[:, 2].astype(np.uint32))
                uniq2, inv = np.unique(pk, return_inverse=True)
                idxs = np.zeros(len(uniq2), dtype=np.uint8)
                for k, u in enumerate(uniq2):
                    c = (int(u) >> 16, (int(u) >> 8) & 255, int(u) & 255)
                    idxs[k] = cmap.get(c, 1)
                sub[vis] = idxs[inv]
            cur['pm'][py:py + h, px:px + w] = sub
            tex_rects.setdefault(tid, []).append((rc, l, t, r, b, cur, px, py, w, h))
            cur['x'] += w
            if h > cur['rowh']:
                cur['rowh'] = h
    for pi, pg in enumerate(pages):
        pg['index'] = pi

    if len(pages) > 12:
        raise RuntimeError('pack needs %d pages (max 12)' % len(pages))

    # ---- serialize pack ----
    npages = len(pages)
    hdr_size = 32
    pages_off = hdr_size
    cluts_off = pages_off + npages * 65536
    tex_off = cluts_off + npages * 512
    out = bytearray()
    out += b'PAK2'
    out += struct.pack('<IIIII', npages, pages_off, cluts_off, tex_off, 0)
    out += b'\x00' * (hdr_size - len(out))
    for pg in pages:
        out += pg['pm'].tobytes()
    for pg in pages:
        out += struct.pack('<256H', *pg['clut'])

    tex_entries = []
    rect_lookup = {}
    for rc, l, t, r, b, pg, px, py, w, h in []:
        pass
    # build per (tid, rect) -> (page, px, py, w, h)
    for tid, lst in tex_rects.items():
        for rc, l, t, r, b, pg, px, py, w, h in lst:
            rect_lookup[(tid, rc)] = (pg['index'], px, py, w, h)

    for tid in sorted(tex_map.keys()):
        path = tex_map[tid]
        arr = load_img(path)
        H, W = arr.shape[:2]
        rect_list = []
        if tid in rects_by_tex:
            for rc in sorted(rects_by_tex[tid]):
                key = (tid, rc)
                if key in rect_lookup:
                    pi, px, py, w, h = rect_lookup[key]
                    l, t, r, b = clamp_rect(rc, W, H)
                    rect_list.append((rc[0], rc[1], rc[2], rc[3], pi, px, py, w, h))
        nb = path.encode('ascii')
        assert len(nb) < 64, nb
        out += nb.ljust(64, b'\x00')
        out += struct.pack('<hhHH', W, H, len(rect_list), 0)
        out += struct.pack('<I', 0)
        for (l, t, r, b, pi, px, py, w, h) in rect_list:
            out += struct.pack('<hhhhBBBBHH', l, t, r, b, pi, 0, px, py, w, h)
    struct.pack_into('<I', out, 20, len(out))
    return bytes(out), npages


def main():
    os.makedirs(BUILD, exist_ok=True)
    assets = []

    tex_map = parse_textures()
    rects_by_tex = parse_sprite_rects()
    pack, npages = build_pack(tex_map, rects_by_tex)
    print('pack __pack__: pages=%d textures=%d size=%d' % (npages, len(tex_map), len(pack)))
    assets.append(('__pack__', pack))

    text_files = []
    for root, _dirs, files in os.walk(os.path.join(SRC, 'src/settings')):
        for fn in files:
            full = os.path.join(root, fn)
            rel = 'src/settings/' + os.path.relpath(full, os.path.join(SRC, 'src/settings')).replace(os.sep, '/')
            text_files.append((rel, full))
    text_files.sort()
    for rel, full in text_files:
        data = open(full, 'rb').read()
        if data.startswith(b'\xef\xbb\xbf'):
            data = data[3:]
        data = data.replace(b'\r\n', b'\n').replace(b'\r', b'\n')
        assets.append((rel, data))
    print('text files:', len(text_files))

    HDR_SECTORS = 4
    entries = []
    blob = bytearray()
    cur_sector = HDR_SECTORS
    for name, data in assets:
        nb = name.encode('ascii')
        assert len(nb) < 64, nb
        nsect = (len(data) + 2047) // 2048
        entries.append((nb, cur_sector, len(data)))
        blob += data
        blob += b'\x00' * (nsect * 2048 - len(data))
        cur_sector += nsect
    hdr = bytearray(2048 * HDR_SECTORS)
    hdr[0:4] = b'PSX3'
    struct.pack_into('<II', hdr, 4, 1, len(entries))
    off = 12
    for nb, sec, size in entries:
        assert off + 72 <= len(hdr)
        hdr[off:off + 64] = nb.ljust(64, b'\x00')
        struct.pack_into('<II', hdr, off + 64, sec, size)
        off += 72
    out = bytes(hdr) + bytes(blob)
    out_path = os.path.join(BUILD, 'assets.bin')
    with open(out_path, 'wb') as f:
        f.write(out)
    with open(os.path.join(BUILD, 'assets_index.txt'), 'w') as f:
        for nb, sec, size in entries:
            f.write('%-50s sector %5d size %8d\n' % (nb.decode(), sec, size))
    print('wrote %s (%d bytes, %d entries, %d sectors)' % (out_path, len(out), len(entries), cur_sector))


if __name__ == '__main__':
    main()
