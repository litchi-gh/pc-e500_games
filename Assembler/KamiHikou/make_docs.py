"""README のコースの地図を作る（python make_docs.py）。maps.txt から描くので、マップを直したら作り直す。

作るもの（screens/）
  map1.png〜map4.png  ステージごとのコースの地図
横は正しい道に沿った距離（1 マス = 1 ドット）。正しい道を太い線で左から右へ描き、分かれ道で外れる道は、
左と上へ分かれるものを上に、右と下へ分かれるものを下に描く。字はゲームの小さい字（make_data.py の KG）、
色はエミュレータの画面写真（e500 run --png）と同じ。
"""
import contextlib
import importlib.util
import io
import os
import struct
import sys
import zlib

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
BG, FG = (189, 208, 139), (36, 53, 29)     # e500 run --png と同じ
SCALE = 3                                   # 1 ドットを 3 × 3 の画素に
LANE = 11                                   # 外れる道の段の間（ドット）
LEFT, TOP = 34, 22                          # 左の余白（START の字）、上の余白（題）
SLANT = 6                                   # 分かれ道で斜めに離れる長さ（ドット）

spec = importlib.util.spec_from_file_location("make_data", os.path.join(HERE, "make_data.py"))
md = importlib.util.module_from_spec(spec)
with contextlib.redirect_stdout(io.StringIO()):
    spec.loader.exec_module(md)


class Canvas:
    def __init__(self, w, h):
        self.w, self.h = w, h
        self.d = [[0] * w for _ in range(h)]

    def dot(self, x, y):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.d[y][x] = 1

    def hline(self, x0, x1, y, step=1):
        for x in range(min(x0, x1), max(x0, x1) + 1):
            if (x - min(x0, x1)) % step == 0:
                self.dot(x, y)

    def line(self, x0, y0, x1, y1, step=1):
        n = max(abs(x1 - x0), abs(y1 - y0))
        for i in range(n + 1):
            if i % step == 0:
                self.dot(round(x0 + (x1 - x0) * i / max(n, 1)), round(y0 + (y1 - y0) * i / max(n, 1)))

    def pattern(self, x, y, rows):
        """'#' の所に点を打つ。(x, y) は真ん中"""
        h, w = len(rows), len(rows[0])
        for j, r in enumerate(rows):
            for i, c in enumerate(r):
                if c == "#":
                    self.dot(x - w // 2 + i, y - h // 2 + j)

    def text(self, x, y, s):
        """ゲームの小さい字（1 字 = 字の幅 + 1）。(x, y) は左上。幅を返す"""
        for ch in s:
            g = md.KG[ch]
            for j, r in enumerate(g):
                for i, c in enumerate(r):
                    if c == "#":
                        self.dot(x + i, y + j)
            x += len(g[0]) + 1
        return x

    def png(self, path):
        W, H = self.w * SCALE, self.h * SCALE
        rows = []
        for y in range(H):
            line = bytearray()
            for x in range(W):
                line += bytes(FG if self.d[y // SCALE][x // SCALE] else BG)
            rows.append(b"\x00" + bytes(line))

        def chunk(t, d):
            return struct.pack(">I", len(d)) + t + d + struct.pack(">I", zlib.crc32(t + d) & 0xFFFFFFFF)
        with open(path, "wb") as f:
            f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", W, H, 8, 2, 0, 0, 0))
                    + chunk(b"IDAT", zlib.compress(b"".join(rows), 9)) + chunk(b"IEND", b""))


def text_w(s):
    return sum(len(md.KG[c][0]) + 1 for c in s) - 1


RING = [".###.", "#...#", "#...#", "#...#", ".###."]
SRING = [".###.", "#####", "#####", "#####", ".###."]
ITEM = ["..#..", ".#.#.", "#...#", ".#.#.", "..#.."]
CROSS = ["#...#", ".#.#.", "..#..", ".#.#.", "#...#"]
ARROW = {"L": ["..#....", ".##....", "#######", ".##....", "..#...."],
         "R": ["....#..", "....##.", "#######", "....##.", "....#.."],
         "U": ["..#..", ".###.", "#####", "..#..", "..#..", "..#..", "..#.."],
         "D": ["..#..", "..#..", "..#..", "..#..", "#####", ".###.", "..#.."]}
OPP = {"L": "R", "R": "L", "U": "D", "D": "U"}


def main_route(st):
    segs = st["segs"]
    name, out = st["order"][0], []
    while name in segs:
        out.append(name)
        s = segs[name]
        name = s.br[1] if s.br and (s.next == "-" or s.br[2] == "main") else s.next
    return out


def stage_map(st):
    segs = st["segs"]
    route = main_route(st)
    pos, x = {}, 0
    for n in route:
        pos[n] = x
        x += segs[n].len
    length = x
    # 外れる道: 分かれ目の x、上か下か、通る seg、終わり（DEAD か、戻る seg）、種類
    sides = []
    for n in route:
        s = segs[n]
        if not s.br:
            continue
        d, t, kind = s.br
        if kind == "main":
            start, way, kind = s.next, OPP[d], "straight"
        else:
            start, way = t, d
        chain, name = [], start
        while name in segs and name not in pos:
            chain.append(name)
            name = segs[name].next
        sides.append({"x": pos[n] + s.len, "up": way in ("L", "U"), "chain": chain, "end": name, "kind": kind,
                      "go": d if s.br[2] == "main" else OPP[d]})
    # 段: 同じ側で、x の範囲が重ならない、いちばん近い段
    used = {True: [], False: []}
    for sd in sides:
        ln = sum(segs[c].len for c in sd["chain"])
        sd["len"] = ln
        # 戻る道（裏ルート）は、正しい道の上で離れてから戻るまでの幅に縮めて（伸ばして）描く
        sd["x1"] = max(pos[sd["end"]], sd["x"] + SLANT * 2 + 12) if sd["end"] in pos else sd["x"] + SLANT + ln
        lane = 1
        while any(l == lane and not (sd["x1"] + 12 < a or b + 12 < sd["x"]) for l, a, b in used[sd["up"]]):
            lane += 1
        used[sd["up"]].append((lane, sd["x"], sd["x1"]))
        sd["lane"] = lane
    up_lanes = max([l for l, _, _ in used[True]] + [0])
    down_lanes = max([l for l, _, _ in used[False]] + [0])
    y0 = TOP + 8 + up_lanes * LANE
    W = LEFT + length + 40
    H = y0 + down_lanes * LANE + 26
    c = Canvas(W, H)
    c.text(2, 2, f"STAGE {st['no']}  {st['name']} - {st['sub']}")
    c.text(LEFT + length - text_w(f"{length}") + 1, 2, f"{length}")
    X = lambda v: LEFT + v
    # 正しい道（太い線）、START、GOAL
    c.hline(X(0), X(length), y0)
    c.hline(X(0), X(length), y0 + 1)
    c.text(2, y0 - 3, "START")
    c.pattern(X(length) + 3, y0, ["######", "#....#", "#.##.#", "#.##.#", "#....#", "######"])
    c.text(X(length) + 8, y0 - 3, "GOAL")
    # 50 マスごとの目盛り
    for m in range(0, length + 1, 50):
        c.line(X(m), H - 14, X(m), H - 12)
        c.text(X(m) - text_w(str(m)) // 2, H - 10, str(m))
    c.hline(X(0), X(length), H - 14)
    # 横風: 区間の上に >> か <<
    for n in route:
        s = segs[n]
        if getattr(s, "xwind", None):
            sym = ">" if s.xwind == "R" else "<"
            for xx in range(pos[n] + 2, pos[n] + s.len - 4, 8):
                c.text(X(xx), y0 - 10, sym)
    # 物: リング、アイテム、板（線の下の点）
    def objs(seg, x0, y, k=1.0):
        for step, kind, _, _ in segs[seg].objs:
            x = X(round(x0 + step * k))
            if kind == "ring":
                c.pattern(x, y, RING)
            elif kind == "sring":
                c.pattern(x, y, SRING)
            elif kind in ("tape", "wind", "map"):
                c.pattern(x, y, ITEM)
            else:
                c.dot(x, y + 4)
    for n in route:
        objs(n, pos[n], y0)
    # 外れる道
    for sd in sides:
        ly = y0 + (-1 if sd["up"] else 1) * sd["lane"] * LANE
        xa, step = X(sd["x"]), (2 if sd["end"] == "DEAD" else 1)
        c.line(xa, y0, xa + SLANT, ly, step)
        x = sd["x"] + SLANT
        k = 1.0 if sd["end"] == "DEAD" else (sd["x1"] - sd["x"] - SLANT * 2) / sd["len"]
        for n in sd["chain"]:
            objs(n, x, ly, k)
            x += segs[n].len * k
        if sd["end"] == "DEAD":
            c.hline(xa + SLANT, X(round(x)), ly, step)
            c.pattern(X(round(x)) + 3, ly, CROSS)
        else:                                       # 正しい道に戻る
            xb = X(sd["x1"])
            c.hline(xa + SLANT, xb - SLANT, ly)
            c.line(xb - SLANT, ly, xb, y0)
        # 分かれ道で進む向き（ゲームの矢印と同じ）: 道の外れる側と反対に
        g = ARROW[sd["go"]]
        c.pattern(xa, y0 + (7 if sd["up"] else -7), g)
    return c


def main():
    for st in md.parse_maps():
        path = os.path.join(HERE, "screens", f"map{st['no']}.png")
        stage_map(st).png(path)
        print(path)


if __name__ == "__main__":
    main()
