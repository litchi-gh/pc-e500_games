# make_data.py: KAMIHIKOU の表、マップ、絵、文字、曲を作る
#   python make_data.py
# 作るもの（すべてこのフォルダ）:
#   font_s.bin、font_b.bin  字（小 5 × 7 の細い丸い字と、それを 2 倍にした中抜きの大きい字）
#   title.bin    タイトルの黒の面（title_src.png の「神飛行」を縮めたもの、副題）
#   title_g.bin  タイトルの左に交互に送る 2 枚（「神飛行」のまわりの灰色のにじみ）
#   tables.inc   奥行きの表（幅、高さ）、かけ算の表、最初のマスの表
#   maps.inc     ステージの表とマップ（maps.txt から）
#   sprites.inc  紙飛行機、案内の矢印、計器の札
#   text.inc     画面に出す文字列（ASCII）
#   sound_data.inc  曲の表
import math
import os
import re
import sys
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(HERE, "..", "PokeRacer"))
import make_data as pr  # noqa: E402  ポケレーサーの音の高さの表（NOTE）、文字コードの確かめ、画面の並び

# ---- 決まった数（kamihikou.asm と同じ） ----
STEP = 128          # 1 マスの奥行き
NSL = 8             # 描く奥行きの段（スライス）の数
Z0 = 256            # いちばん手前のスライスの奥行き（- マスの中の位置）
KX = 36             # 横の投影: 幅 256 が奥行き 128 で 72 ドット
KY = 32             # 縦の投影 × 4: 高さ 256 が奥行き 128 で 16 ドット（64 / 4）
NEAR = 6            # これより奥のスライスは 2 マスおき（view.inc と同じ）
ZMAX = Z0 + (NEAR - 1) * STEP + (NSL - NEAR) * 2 * STEP
OBJ_TYPES = {"ring": 1, "sring": 6, "tape": 2, "lift": 3, "wind": 4, "map": 5,
             "top": 8, "bottom": 9, "left": 10, "right": 11, "hbar": 12, "vbar": 13}
DIRS = {"L": 1, "R": 2, "U": 3, "D": 4}
KINDS = {"main": 0, "secret": 1, "death": 2}
OPP = {1: 2, 2: 1, 3: 4, 4: 3}    # 反対の向き


def out(name, data):
    with open(os.path.join(HERE, name), "wb") as f:
        f.write(data)


def write(name, text):
    with open(os.path.join(HERE, name), "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


def db(vals):
    return ",".join(str(v & 0xFF) for v in vals)


# ======================================================================
# 字（KAMIHIKOU のもの）。細く、角の丸い、幅 4 ドットの字（M、T、V、W、Y などは 5）
#   小（7 ドットの高さ、6 ドットおき）  知らせ、得点、札
#   大（小を 2 倍にして輪郭だけにした中抜きの字、12 × 16 の升）  STAGE 1、GAME OVER など
# ======================================================================
KG = {}


def kglyph(ch, *rows):
    assert len(rows) == 7 and all(len(r) <= 5 for r in rows), ch
    w = max(len(r) for r in rows)
    KG[ch] = [r.ljust(w, '.') for r in rows]


kglyph(' ', "....", "....", "....", "....", "....", "....", "....")
kglyph('!', ".#..", ".#..", ".#..", ".#..", ".#..", "....", ".#..")
kglyph("'", ".#..", ".#..", "#...", "....", "....", "....", "....")
kglyph('+', "....", ".#..", ".#..", "###.", ".#..", ".#..", "....")
kglyph('-', "....", "....", "....", "###.", "....", "....", "....")
kglyph('.', "....", "....", "....", "....", "....", "....", ".#..")
kglyph(',', "....", "....", "....", "....", "....", ".#..", "#...")
kglyph(':', "....", ".#..", "....", "....", "....", ".#..", "....")
kglyph('/', "...#", "...#", "..#.", ".##.", ".#..", "#...", "#...")
kglyph('?', ".##.", "#..#", "...#", "..#.", ".#..", "....", ".#..")
kglyph('<', "....", "..#.", ".#..", "#...", ".#..", "..#.", "....")
kglyph('>', "....", "#...", ".#..", "..#.", ".#..", "#...", "....")
kglyph('*', "....", "#..#", ".##.", "####", ".##.", "#..#", "....")
kglyph('0', ".##.", "#..#", "#.##", "#..#", "##.#", "#..#", ".##.")
kglyph('1', ".#..", "##..", ".#..", ".#..", ".#..", ".#..", "###.")
kglyph('2', ".##.", "#..#", "...#", "..#.", ".#..", "#...", "####")
kglyph('3', "###.", "...#", "...#", ".##.", "...#", "...#", "###.")
kglyph('4', "..#.", ".##.", "#.#.", "#.#.", "####", "..#.", "..#.")
kglyph('5', "####", "#...", "###.", "...#", "...#", "#..#", ".##.")
kglyph('6', ".##.", "#...", "#...", "###.", "#..#", "#..#", ".##.")
kglyph('7', "####", "...#", "..#.", "..#.", ".#..", ".#..", ".#..")
kglyph('8', ".##.", "#..#", "#..#", ".##.", "#..#", "#..#", ".##.")
kglyph('9', ".##.", "#..#", "#..#", ".###", "...#", "...#", ".##.")
kglyph('A', ".##.", "#..#", "#..#", "####", "#..#", "#..#", "#..#")
kglyph('B', "###.", "#..#", "#..#", "###.", "#..#", "#..#", "###.")
kglyph('C', ".###", "#...", "#...", "#...", "#...", "#...", ".###")
kglyph('D', "##..", "#.#.", "#..#", "#..#", "#..#", "#.#.", "##..")
kglyph('E', "####", "#...", "#...", "###.", "#...", "#...", "####")
kglyph('F', "####", "#...", "#...", "###.", "#...", "#...", "#...")
kglyph('G', ".###", "#...", "#...", "#.##", "#..#", "#..#", ".###")
kglyph('H', "#..#", "#..#", "#..#", "####", "#..#", "#..#", "#..#")
kglyph('I', "###.", ".#..", ".#..", ".#..", ".#..", ".#..", "###.")
kglyph('J', "..##", "...#", "...#", "...#", "...#", "#..#", ".##.")
kglyph('K', "#..#", "#.#.", "##..", "##..", "#.#.", "#..#", "#..#")
kglyph('L', "#...", "#...", "#...", "#...", "#...", "#...", "####")
kglyph('M', "#...#", "##.##", "#.#.#", "#.#.#", "#...#", "#...#", "#...#")
kglyph('N', "#..#", "##.#", "##.#", "#.##", "#.##", "#..#", "#..#")
kglyph('O', ".##.", "#..#", "#..#", "#..#", "#..#", "#..#", ".##.")
kglyph('P', "###.", "#..#", "#..#", "###.", "#...", "#...", "#...")
kglyph('Q', ".##.", "#..#", "#..#", "#..#", "#..#", "#.#.", ".#.#")
kglyph('R', "###.", "#..#", "#..#", "###.", "#.#.", "#..#", "#..#")
kglyph('S', ".###", "#...", "#...", ".##.", "...#", "...#", "###.")
kglyph('T', "#####", "..#..", "..#..", "..#..", "..#..", "..#..", "..#..")
kglyph('U', "#..#", "#..#", "#..#", "#..#", "#..#", "#..#", ".##.")
kglyph('V', "#...#", "#...#", "#...#", "#...#", ".#.#.", ".#.#.", "..#..")
kglyph('W', "#...#", "#...#", "#...#", "#.#.#", "#.#.#", "##.##", "#...#")
kglyph('X', "#..#", "#..#", ".##.", ".##.", ".##.", "#..#", "#..#")
kglyph('Y', "#...#", "#...#", ".#.#.", "..#..", "..#..", "..#..", "..#..")
kglyph('Z', "####", "...#", "..#.", ".#..", "#...", "#...", "####")


def kfont_small():
    """64 字 × 6 バイト（20h〜5Fh）。1 字は 5 桁 + 空き"""
    b = bytearray(64 * 6)
    for ch, rows in KG.items():
        i = ord(ch) - 0x20
        for x in range(len(rows[0])):
            b[i * 6 + x] = sum((rows[y][x] == '#') << y for y in range(7))
    return bytes(b)


def kfont_big():
    """64 字 × 24 バイト（12 × 16 の升、上の行 12、下の行 12）。小さい字を 2 倍にして、輪郭だけを描く（中抜き）"""
    b = bytearray(64 * 24)
    for ch, rows in KG.items():
        w = len(rows[0])
        solid = [[0] * 12 for _ in range(16)]
        for y in range(7):
            for x in range(w):
                if rows[y][x] == '#':
                    for dy in range(2):
                        for dx in range(2):
                            solid[1 + y * 2 + dy][1 + x * 2 + dx] = 1
        cell = [[0] * 12 for _ in range(16)]
        for y in range(16):
            for x in range(12):
                if solid[y][x]:
                    continue
                if any(0 <= y + dy < 16 and 0 <= x + dx < 12 and solid[y + dy][x + dx]
                       for dy in (-1, 0, 1) for dx in (-1, 0, 1)):
                    cell[y][x] = 1
        i = ord(ch) - 0x20
        for r in range(2):
            for x in range(12):
                b[i * 24 + r * 12 + x] = sum(cell[r * 8 + k][x] << k for k in range(8))
    return bytes(b)


SEG7 = {'0': "abcdef", '1': "bc", '2': "abged", '3': "abgcd", '4': "fgbc", '5': "afgcd", '6': "afgedc",
        '7': "abc", '8': "abcdefg", '9': "abcdfg"}


def seg_digit(ch):
    """得点の数字: 細い 7 セグメント（幅 3、7 行。まっすぐ）。
    ch = '.' は上の桁の 0（小さな点）"""
    g = [[0] * 4 for _ in range(7)]
    if ch == '.':
        g[6][1] = 1
        return g
    sg = SEG7[ch]
    def put(x, y):
        g[y][x] = 1
    for x in range(3):
        if 'a' in sg:
            put(x, 0)
        if 'g' in sg:
            put(x, 3)
        if 'd' in sg:
            put(x, 6)
    for y in (1, 2):
        if 'f' in sg:
            put(0, y)
        if 'b' in sg:
            put(2, y)
    for y in (4, 5):
        if 'e' in sg:
            put(0, y)
        if 'c' in sg:
            put(2, y)
    return g


def digit_font():
    """得点の数字 11 字（0〜9、上の桁の 0 の点）× 6 バイト（1 桁 1 バイト、y = 0〜6）"""
    b = bytearray()
    for ch in "0123456789.":
        g = seg_digit(ch)
        for x in range(6):
            b.append(sum(g[y][x] << y for y in range(7)) if x < 4 else 0)
    return bytes(b)


def kbadge(text):
    """計器の札: 小さい字（5 × 7、まっすぐ）を 1 ドットあけて並べる（y = 0〜6。1 桁 1 バイト）"""
    cols = []
    for ch in text:
        g = KG[ch]
        for x in range(len(g[0])):
            cols.append(sum((g[y][x] == '#') << y for y in range(7)))
        cols.append(0)
    return bytes(cols[:-1])


# ======================================================================
# 表
# ======================================================================
def tables_inc():
    L = ["; tables.inc: make_data.py が作る（手で直さない）", ""]
    n = ZMAX // 8 + 2
    hx = [min(255, round(KX * 256 / max(8 * i + 4, 1))) for i in range(n)]
    hy = [min(255, round(KY * 256 / max(8 * i + 4, 1))) for i in range(n)]
    L.append(f"; 奥行き z の幅（中心から壁まで、ドット）。z ÷ 8 で引く（{n} 個）")
    for name, t in (("hx_tab", hx), ("hy_tab", hy)):
        L.append(f"{name}:")
        for i in range(0, n, 16):
            L.append("        DB    " + db(t[i:i + 16]))
    L.append("; かけ算の表: qs_tab[n] = n × n ÷ 4（n = 0〜510）。a × b = qs[a + b] - qs[|a - b|]")
    L.append("qs_tab:")
    q = [k * k // 4 for k in range(511)]
    for i in range(0, 511, 12):
        L.append("        DW    " + ",".join(str(v) for v in q[i:i + 12]))
    # 最初のスライス（奥行き z0 = 256 - ph）までの曲がり: X = c × f2 / 64、傾き = c × f1 / 64（f = z0 / 128）
    f2 = [round(((Z0 - ph) / STEP) ** 2 / 2 * 64) for ph in range(STEP)]
    f1 = [round((Z0 - ph) / STEP * 64) for ph in range(STEP)]
    L.append("; 最初のスライスまでの曲がり（マスの中の位置 ph で引く）: f2 = f × f ÷ 2 × 64、f1 = f × 64")
    for name, t in (("f2_tab", f2), ("f1_tab", f1)):
        L.append(f"{name}:")
        for i in range(0, STEP, 16):
            L.append("        DB    " + db(t[i:i + 16]))
    L.append("; y ごとに 8 バイト: 仮想画面の行の先頭（DP）、ビット、下へ行を越えられる回数 + 1、上へ + 1、空き")
    L.append("ytab:")
    for y in range(32):
        L.append(f"        DP    screen+{(y >> 3) * 240}")
        L.append(f"        DB    ${1 << (y & 7):02X},{4 - (y >> 3)},{(y >> 3) + 1},0,0")
    return "\n".join(L) + "\n"


# ======================================================================
# マップ（maps.txt）
# ======================================================================
class Seg:
    def __init__(self, name, ln, cx, cy, nxt, br):
        self.name, self.len, self.cx, self.cy, self.next, self.br = name, ln, cx, cy, nxt, br
        self.objs = []


def parse_maps():
    stages = []
    st = None
    with open(os.path.join(HERE, "maps.txt"), encoding="utf-8") as f:
        for no, line in enumerate(f, 1):
            line = line.split("#", 1)[0].strip()
            if not line:
                continue
            w = line.split()
            where = f"maps.txt {no} 行"
            if w[0] == "stage":
                m = re.match(r'stage\s+(\d+)\s+"([^"]*)"\s+"([^"]*)"\s+speed\s+(\d+)', line)
                assert m, where
                st = {"no": int(m[1]), "name": m[2], "sub": m[3], "speed": int(m[4]), "segs": {}, "order": []}
                stages.append(st)
            elif w[0] == "seg":
                assert len(w) in (6, 9), where
                ln, cx, cy = int(w[2]), int(w[3]), int(w[4])
                assert 3 <= ln <= 250 and -60 <= cx <= 60 and -60 <= cy <= 60, where
                br = None
                if len(w) == 9:
                    assert w[6] in DIRS and w[8] in KINDS, where
                    assert w[5] != "-", where + " Y 字の分かれ道は、もう一方の行き先（つぎ）も書く"
                    br = (w[6], w[7], w[8])
                assert w[1] not in st["segs"], where + " 同じ名前"
                st["segs"][w[1]] = Seg(w[1], ln, cx, cy, w[5], br)
                st["order"].append(w[1])
            elif w[0] == "crosswind":
                assert len(w) == 3 and w[2] in ("L", "R"), where
                st["segs"][w[1]].xwind = w[2]
            elif w[0] in ("ring", "item", "block"):
                s = st["segs"][w[1]]
                step = int(w[2])
                assert 0 <= step < s.len, where
                if w[0] == "ring":
                    x, y = (int(w[3]), int(w[4])) if len(w) >= 5 else (0, 0)
                    assert abs(x) <= 120 and abs(y) <= 120, where
                    s.objs.append((step, "ring", x, y))
                elif w[0] == "item":
                    x, y = int(w[4]), int(w[5])
                    assert w[3] in ("tape", "wind", "map") and abs(x) <= 160 and abs(y) <= 160, where
                    s.objs.append((step, w[3], x, y))
                else:
                    assert w[3] in ("top", "bottom", "left", "right", "hbar", "vbar"), where
                    s.objs.append((step, w[3], 0, 0))
            else:
                raise ValueError(where)
    for st in stages:
        check_stage(st)
    return stages


def outs(st, s):
    """(行き先, 種類) の列。forced（まっすぐがない）ならまっすぐは入れない"""
    r = []
    if s.next != "-":
        r.append((s.next, "straight"))
    if s.br:
        r.append((s.br[1], s.br[2]))
    return r


def check_stage(st):
    segs = st["segs"]
    for s in segs.values():
        for t, _ in outs(st, s):
            assert t in ("DEAD", "GOAL") or t in segs, f"stage {st['no']}: {s.name} の行き先 {t} がない"
        assert s.next != "-", f"{s.name}: つぎがない"
    memo = {}

    def good(name, depth=0):
        if name == "GOAL":
            return True
        if name == "DEAD":
            return False
        assert depth < 200, "マップが輪になっている"
        if name not in memo:
            memo[name] = any(good(t, depth + 1) for t, _ in outs(st, segs[name]))
        return memo[name]

    start = st["order"][0]
    assert good(start), f"stage {st['no']}: ゴールに着けない"
    for s in segs.values():
        s.arrow = 0
        s.flags = 0
        if s.br:
            d, t, kind = s.br
            s.flags = DIRS[d] | (KINDS[kind] << 4) | (0x80 if s.next == "-" else 0)
            if kind == "death":
                assert not good(t), f"{s.name}: death の道がゴールへ着く"
            else:
                assert good(t), f"{s.name}: {kind} の道がゴールへ着かない"
            straight_ok = s.next != "-" and good(s.next)
            if kind == "main":
                s.arrow = DIRS[d]           # 分かれ道の側
            else:
                s.arrow = OPP[DIRS[d]]      # 反対の側（裏ルート、行き止まりの道ではないほう）
            if kind != "main" and not straight_ok:
                print(f"注意: stage {st['no']} {s.name}: まっすぐがゴールへ着かない")
    # 横風: ビット 3 = 横風の区間、ビット 6 = 1 なら左へ吹く
    for s in segs.values():
        if getattr(s, "xwind", None):
            s.flags |= 0x08 | (0x40 if s.xwind == "L" else 0)
    # 正しい道（矢印のとおり）に入る seg
    main = set()
    name = start
    while name in segs and name not in main:
        main.add(name)
        s = segs[name]
        if s.br and (s.next == "-" or s.br[2] == "main"):
            name = s.br[1]
        else:
            name = s.next
    st["main"] = main
    for s in segs.values():
        s.objs.sort()
        for o in s.objs:
            if o[1] == "ring" and s.name not in main:
                s.objs[s.objs.index(o)] = (o[0], "sring", o[2], o[3])    # 裏ルートのリング
    # 長さ（正しい道）
    st["length"] = sum(segs[n].len for n in main)
    # 板を出す難易度（種類のバイトのビット 6〜7）: 正しい道に沿って、ほかの道は後から、4 枚ごとに
    # 1 枚目と 3 枚目は全部、2 枚目は NORMAL から、4 枚目は HARD だけ（EASY 約 1/2、NORMAL 約 3/4）
    order = []
    name = start
    seen = set()
    while name in segs and name not in seen:
        seen.add(name)
        order.append(name)
        s = segs[name]
        name = s.br[1] if s.br and (s.next == "-" or s.br[2] == "main") else s.next
    order += [n for n in st["order"] if n not in seen]
    st["tier"] = {}
    i = 0
    for n in order:
        for o in segs[n].objs:
            if OBJ_TYPES[o[1]] >= 8:
                st["tier"][(n, o[0])] = (0, 1, 0, 2)[i % 4]
                i += 1


def maps_inc(stages):
    L = ["; maps.inc: make_data.py が maps.txt から作る（手で直さない）",
         "; seg: 長さ、横のカーブ、縦のカーブ、分かれ道（ビット 0〜2 向き、4〜5 種類、7 まっすぐなし）、",
         ";      矢印、DP つぎ（0 行き止まり、1 出口）、DP 分かれ道の行き先、DP 物",
         "; 物: マス、種類（ビット 6〜7 は出す難易度: 0 全部、1 NORMAL から、2 HARD だけ）、x ÷ 2、y ÷ 2（マス FFh で終わり）", ""]
    L.append("stage_tab:")
    for st in stages:
        L.append(f"        DP    st{st['no']}_{st['order'][0]}")
        L.append(f"        DB    {st['speed']}")
        L.append(f"        DP    s_stname{st['no']},s_stsub{st['no']}")
    for st in stages:
        p = f"st{st['no']}_"

        def ref(t):
            return {"DEAD": "0", "GOAL": "1"}.get(t, p + t) if t != "-" else "0"
        L.append("")
        L.append(f"; ---- ステージ {st['no']} {st['name']}（正しい道の長さ {st['length']} マス） ----")
        for n in st["order"]:
            s = st["segs"][n]
            bt = ref(s.br[1]) if s.br else "0"
            L.append(f"{p}{n}: DB {s.len},{s.cx & 0xFF},{s.cy & 0xFF},${s.flags:02X},{s.arrow}")
            L.append(f"        DP    {ref(s.next)},{bt},{p}{n}_o")
        for n in st["order"]:
            s = st["segs"][n]
            vals = []
            for step, t, x, y in s.objs:
                tier = st["tier"].get((n, step), 0) if OBJ_TYPES[t] >= 8 else 0
                vals += [step, OBJ_TYPES[t] | (tier << 6), (x // 2) & 0xFF, (y // 2) & 0xFF]
            vals.append(255)
            L.append(f"{p}{n}_o: DB " + ",".join(str(v) for v in vals))
    return "\n".join(L) + "\n"


# ======================================================================
# 絵
# ======================================================================
def raster(lines, w, h, ox, oy):
    """線の列 ((x0,y0),(x1,y1)) をドットに。中心 (ox, oy)"""
    px = [[0] * w for _ in range(h)]
    for (x0, y0), (x1, y1) in lines:
        n = max(abs(x1 - x0), abs(y1 - y0)) * 4 + 1
        for i in range(int(n) + 1):
            t = i / n
            x = round(ox + x0 + (x1 - x0) * t)
            y = round(oy + y0 + (y1 - y0) * t)
            if 0 <= x < w and 0 <= y < h:
                px[y][x] = 1
    return px


PW = 19     # 紙飛行機の幅


def plane_frame(bank, pitch):
    """後ろから見た紙飛行機: V の字の翼と、下へのびる折り目。bank: 左右に傾ける角度、pitch: 上下"""
    pts = [((-8, -2.2), (0, 1)), ((8, -2.2), (0, 1)), ((0, 1), (0, 3.2 - pitch * 0.8)),
           ((-8, -2.2), (-6.5, -1.2))]
    a = math.radians(bank)
    rot = []
    for p, q in pts:
        rp = []
        for x, y in (p, q):
            rp.append((x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a) + pitch * 0.6))
        rot.append(rp)
    return raster(rot, PW, 8, PW // 2, 3.5)


CRUMPLE = [
    ["...................",
     "...#...........#...",
     "....##.......##....",
     "......##.#.##......",
     ".......#####.......",
     "........###........",
     ".........#.........",
     "..................."],
    ["...................",
     ".......##.#........",
     ".....#..##.##......",
     "......#####.#......",
     ".....##.#.###......",
     "......###.##.......",
     "........#..........",
     "..................."],
    ["...................",
     "...................",
     ".......##.##.......",
     "......#.###.#......",
     "......##.#.##......",
     ".......#####.......",
     "...................",
     "..................."],
    ["...................",
     "...................",
     "...................",
     "........#.#........",
     ".......#####.......",
     "........###........",
     "...................",
     "..................."],
    ["...................",
     "...................",
     "...................",
     "...................",
     ".........#.........",
     "........#.#........",
     "...................",
     "..................."],
    ["..................."] * 8,
]


def sprite_bytes(px):
    """1 バイト行のスプライト: 桁ごとに、消す形（周り 1 ドットを白く）、描く形"""
    h, w = len(px), len(px[0])
    mask, ink = [], []
    for x in range(w):
        m = d = 0
        for y in range(h):
            if px[y][x]:
                d |= 1 << y
            if any(0 <= x + dx < w and 0 <= y + dy < h and px[y + dy][x + dx]
                   for dx in (-1, 0, 1) for dy in (-1, 0, 1)):
                m |= 1 << y
        mask.append(0xFF ^ m)
        ink.append(d)
    return mask + ink


def arrow_px(kind):
    """案内の矢印（32 × 32）。L 左、R 右、F まっすぐ、U 天井の穴、D 床の穴、O 上を越える、N 下をくぐる"""
    w, h = 32, 32
    px = [[0] * w for _ in range(h)]

    def tri(ax, ay, bx, by, cx, cy):
        for y in range(h):
            for x in range(w):
                px_, py_ = x + 0.5, y + 0.5
                d1 = (px_ - bx) * (ay - by) - (ax - bx) * (py_ - by)
                d2 = (px_ - cx) * (by - cy) - (bx - cx) * (py_ - cy)
                d3 = (px_ - ax) * (cy - ay) - (cx - ax) * (py_ - ay)
                neg = d1 < 0 or d2 < 0 or d3 < 0
                pos = d1 > 0 or d2 > 0 or d3 > 0
                if not (neg and pos):
                    px[y][x] = 1

    def box(x0, y0, x1, y1):
        for y in range(y0, y1):
            for x in range(x0, x1):
                px[y][x] = 1
    if kind in "LR":
        tri(0, 16, 17, 1, 17, 31)
        box(16, 10, 32, 22)
        if kind == "R":
            px = [r[::-1] for r in px]
    elif kind == "F":
        tri(16, 0, 2, 15, 30, 15)
        box(10, 14, 22, 32)
    elif kind in "UD":
        box(3, 0, 29, 4)
        tri(16, 5, 3, 18, 29, 18)
        box(10, 17, 22, 32)
        if kind == "D":
            px = px[::-1]
    elif kind in "ON":                  # 横に広がる板をよける: O 上を越える、N 下をくぐる
        for y in range(25, 32):         # 網かけの板
            for x in range(2, 30):
                px[y][x] = (x + y) % 2 == 0 or y in (25, 31)
        tri(16, 0, 4, 12, 28, 12)
        box(11, 11, 21, 21)
        if kind == "N":
            px = px[::-1]
    return px


def to_rows(px, rows):
    """px（h × w、h = 8 × rows）を行ごとのバイト列に"""
    w = len(px[0])
    b = bytearray()
    for r in range(rows):
        for x in range(w):
            b.append(sum(px[r * 8 + k][x] << k for k in range(8) if r * 8 + k < len(px)))
    return bytes(b)


def item_px(kind):
    """アイテムの印（5 × 5）。tape は十字、lift は上向き、wind は >>、map は四角"""
    pics = {
        "tape": ["..#..", "..#..", "#####", "..#..", "..#.."],
        "lift": ["..#..", ".###.", "#.#.#", "..#..", "..#.."],
        "wind": ["#..#.", ".#..#", "..#..", ".#..#", "#..#."],
        "map": ["#####", "#.#.#", "#####", "#.#.#", "#####"],
    }
    return pics[kind]


def title_plane_px():
    """タイトルの紙飛行機（横から見た形、右向き、48 × 16）と、後ろの風の線"""
    w, h = 48, 16
    lines = [((14, 1), (47, 8)), ((14, 1), (22, 8)), ((22, 8), (47, 8)),      # 上の翼
             ((22, 8), (28, 14)), ((28, 14), (47, 8)),                       # 下の折り目
             ((16, 3), (40, 7))]                                             # 翼の折り目
    px = raster(lines, w, h, 0, 0)
    for x in range(0, 12, 3):                                                # 風の線
        px[5][x] = 1
        if x % 2 == 0:
            px[10][x + 4] = 1
    return px


def read_png_ink(path):
    """PNG（8 ビット、RGBA か RGB、インターレースなし）を読み、墨の濃さ（0〜255）の 2 次元の表にする。
    透明な所と白い所が 0。標準のライブラリ（zlib）だけで読む"""
    d = open(path, 'rb').read()
    assert d[:8] == b'\x89PNG\r\n\x1a\n', path
    pos, idat = 8, b''
    while pos < len(d):
        ln = int.from_bytes(d[pos:pos + 4], 'big')
        typ = d[pos + 4:pos + 8]
        body = d[pos + 8:pos + 8 + ln]
        if typ == b'IHDR':
            w, h = int.from_bytes(body[0:4], 'big'), int.from_bytes(body[4:8], 'big')
            depth, ctype, inter = body[8], body[9], body[12]
            assert depth == 8 and ctype in (2, 6) and inter == 0, (depth, ctype, inter)
        elif typ == b'IDAT':
            idat += body
        pos += 12 + ln
    bpp = 4 if ctype == 6 else 3
    raw = zlib.decompress(idat)
    stride = w * bpp
    prev = bytearray(stride)
    ink = []
    k = 0
    for y in range(h):
        f = raw[k]
        line = bytearray(raw[k + 1:k + 1 + stride])
        k += 1 + stride
        for x in range(stride):
            a = line[x - bpp] if x >= bpp else 0
            b = prev[x]
            c = prev[x - bpp] if x >= bpp else 0
            if f == 1:
                line[x] = (line[x] + a) & 255
            elif f == 2:
                line[x] = (line[x] + b) & 255
            elif f == 3:
                line[x] = (line[x] + (a + b) // 2) & 255
            elif f == 4:
                pp = a + b - c
                pa, pb, pc = abs(pp - a), abs(pp - b), abs(pp - c)
                line[x] = (line[x] + (a if pa <= pb and pa <= pc else b if pb <= pc else c)) & 255
        prev = line
        row = []
        for x in range(w):
            r, g, bl = line[x * bpp:x * bpp + 3]
            al = line[x * bpp + 3] if bpp == 4 else 255
            row.append(al * (255 - (r + g + bl) // 3) // 255)
        ink.append(row)
    return ink


def ink_groups(ink):
    """墨のある行のかたまり（間に空いた行があるところで分ける）ごとの (x0, y0, x1, y1)"""
    h, w = len(ink), len(ink[0])
    rows = [any(v > 100 for v in ink[y]) for y in range(h)]
    groups, y = [], 0
    while y < h:
        if rows[y]:
            y0 = y
            while y < h and rows[y]:
                y += 1
            xs = [x for x in range(w) if any(ink[yy][x] > 100 for yy in range(y0, y))]
            groups.append((min(xs), y0, max(xs), y - 1))
        y += 1
    return groups


def scale_ink(ink, box, th, thr):
    """box の所を高さ th に縮める（面積で平均し、濃さ thr より濃いドットを 1 に）"""
    x0, y0, x1, y1 = box
    tw = round((x1 - x0 + 1) * th / (y1 - y0 + 1))
    sx, sy = (x1 - x0 + 1) / tw, (y1 - y0 + 1) / th
    out = []
    for j in range(th):
        r = []
        for i in range(tw):
            fx0, fy0 = x0 + i * sx, y0 + j * sy
            fx1, fy1 = fx0 + sx, fy0 + sy
            tot = area = 0.0
            y = int(fy0)
            while y < fy1:
                wy = min(fy1, y + 1) - max(fy0, y)
                x = int(fx0)
                while x < fx1:
                    wx = min(fx1, x + 1) - max(fx0, x)
                    tot += ink[y][x] * wx * wy
                    area += wx * wy
                    x += 1
                y += 1
            r.append(1 if tot / area / 255 > thr else 0)
        out.append(r)
    return out


TITLE_H = 26        # タイトルの「神飛行」の高さ（ドット）


GRAY_W = 96         # タイトルで灰色を出す所の幅（x = 0〜95、4 行）


def title_layers():
    """タイトルの黒の面（240 × 32 のドット）と、灰色の面（「神飛行」のまわり 1 ドットのにじみ）"""
    dots = [[0] * 240 for _ in range(32)]
    ink = read_png_ink(os.path.join(HERE, 'title_src.png'))
    kanji = ink_groups(ink)[0]                       # いちばん上のかたまりが「神飛行」
    k = scale_ink(ink, kanji, TITLE_H, 0.33)
    for y, r in enumerate(k):
        for x, v in enumerate(r):
            dots[y][6 + x] = v
    gray = [[0] * 240 for _ in range(32)]
    for y in range(32):
        for x in range(GRAY_W):
            if not dots[y][x] and any(0 <= y + dy < 32 and 0 <= x + dx < 240 and dots[y + dy][x + dx]
                                      for dy in (-1, 0, 1) for dx in (-1, 0, 1)):
                gray[y][x] = 1
    # 副題: 細い線、斜体の KAMIHIKOU（字の間を 2 ドットあける）、細い線（y = 25〜31。字の所は先に消す）
    word = italic_text("KAMIHIKOU", 2)
    ww = len(word[0])
    sx, sy = 48, 25
    width = 14 + 4 + ww + 2 + 14
    for y in range(sy - 1, 32):
        for x in range(sx - 1, sx + width + 1):
            dots[y][x] = 0
            gray[y][x] = 0
    for x in range(14):
        dots[sy + 4][sx + x] = 1
        dots[sy + 4][sx + width - 14 + x] = 1
    for y in range(7):
        for x in range(ww):
            if word[y][x]:
                dots[sy + y][sx + 18 + x] = 1
    return dots, gray


ITALIC = [2, 2, 1, 1, 1, 0, 0]      # 斜体: 行ごとに右へずらす量（上ほど右）


HUD_SLANT = [1, 1, 1, 1, 0, 0, 0]   # 計器の札の傾き（上半分だけ 1 ドット。得点の数字と同じ）


def italic_text(text, gap, slant=None):
    """小さい字を斜体にして並べた 7 行のドット（タイトルの KAMIHIKOU、PUSH SPACE、計器の札）"""
    sl = slant or ITALIC
    rows = [[] for _ in range(7)]
    for ch in text:
        if ch == ' ':
            for r in rows:
                r += [0] * 4
            continue
        g = KG[ch]
        w = len(g[0])
        for y in range(7):
            r = [0] * (w + max(sl))
            for x in range(w):
                if g[y][x] == '#':
                    r[x + sl[y]] = 1
            rows[y] += r + [0] * gap
    w = max(len(r) for r in rows) - gap
    return [r[:w] for r in rows]


def push_image():
    """タイトルの PUSH SPACE（斜体）。3 行目の x = 168〜239 の 72 バイト（y = 25〜31）"""
    word = italic_text("PUSH SPACE", 1)
    b = bytearray(72)
    for x in range(len(word[0])):
        b[2 + x] = sum(word[y][x] << (y + 1) for y in range(7))
    return bytes(b)


def title_screen():
    """タイトルの黒の面（960 バイト、仮想画面の並び）。紙飛行機と PUSH SPACE はプログラムが描く"""
    return pr.to_screen(title_layers()[0])


def title_gray():
    """タイトルの左（x = 0〜95、4 行）に交互に送る 2 枚の絵（行 × 96 バイト × 2 枚）。
    灰色の点は、x + y + 枚の番号が偶数の枚だけ点ける（市松模様が入れ替わり、灰色に見える）"""
    dots, gray = title_layers()
    b = bytearray()
    for f in range(2):
        for r in range(4):
            for x in range(GRAY_W):
                v = 0
                for k in range(8):
                    y = r * 8 + k
                    if dots[y][x] or (gray[y][x] and (x + y + f) % 2 == 0):
                        v |= 1 << k
                b.append(v)
    return bytes(b)


def sprites_inc():
    L = ["; sprites.inc: make_data.py が作る（手で直さない）", ""]
    L.append(f"; 紙飛行機（幅 {PW}、1 バイト行）: 消す形 {PW} バイト、描く形 {PW} バイト")
    L.append("; 0 まっすぐ、1 左へ傾く、2 右へ傾く、3 上る、4 下る")
    frames = [(0, 0), (-18, 0), (18, 0), (0, -1), (0, 1)]
    L.append("plane_spr:")
    for b, p in frames:
        L.append("        DB    " + db(sprite_bytes(plane_frame(b, p))))
    L.append("; 5〜10: ゲームオーバーで、くしゃくしゃになって消える（折れる、丸まる、小さくなる、点、なし）")
    for art in CRUMPLE:
        px = [[1 if c == '#' else 0 for c in r] for r in art]
        L.append("        DB    " + db(sprite_bytes(px)))
    L.append("; タイトルの紙飛行機（48 桁、1 桁 2 バイト: 上の 8 ドット、下の 8 ドット）")
    L.append("title_plane:")
    tp = title_plane_px()
    col = []
    for x in range(48):
        v = sum(tp[y][x] << y for y in range(16))
        col += [v & 255, v >> 8]
    L.append("        DB    " + db(col[:48]))
    L.append("        DB    " + db(col[48:]))
    L.append("; タイトルの PUSH SPACE（斜体、3 行目の x = 168〜239）")
    L.append("push_img:")
    pb = push_image()
    L.append("        DB    " + db(pb[:36]))
    L.append("        DB    " + db(pb[36:]))
    L.append("; 案内の矢印（28 × 24、3 行 × 28 バイト）: 1 左、2 右、3 上、4 下、5 まっすぐ（使わない）、6 板の上を越える、7 板の下をくぐる")
    L.append("arrow_pics:")
    for k in "LRUDFON":
        L.append("        DB    " + db(to_rows(arrow_px(k), 4)))
    L.append("; アイテムの印（5 桁 × 1 バイト、y = 0〜4）: tape、lift、wind、map")
    L.append("item_pics:")
    for k in ("tape", "lift", "wind", "map"):
        rows = item_px(k)
        L.append("        DB    " + db([sum((rows[y][x] == '#') << y for y in range(5)) for x in range(5)]))
    L.append("; 計器の札: 先頭の 1 バイトが桁数、続けて 1 桁 1 バイト（小さい字）")
    for name, text in (("b_score", "SCORE"), ("b_damage", "DAMAGE")):
        b = badge(text)
        L.append(f"{name}: DB {len(b)}," + db(b) + f"    ; {text}")
    return "\n".join(L) + "\n"


def badge(text):
    return kbadge(text)


# ======================================================================
# 文字列
# ======================================================================
TEXT = [
    ("s_push", "PUSH SPACE"),
    ("s_level", "LEVEL"),
    ("s_lvhelp", "4 6 : SELECT    SPACE : START"),
    ("s_easy", " EASY "),
    ("s_normal", " NORMAL "),
    ("s_hard", " HARD "),
    ("s_stage", "STAGE"),
    ("s_ready", "READY"),
    ("s_go", "GO!"),
    ("s_ring", "NICE RING!"),
    ("s_sring", "SECRET RING!"),
    ("s_tape", "TAPE +REPAIR"),
    ("s_wind", "TAIL WIND!"),
    ("s_xwr", "SIDE WIND >>"),
    ("s_xwl", "<< SIDE WIND"),
    ("s_map", "MAP!"),
    ("s_crash", "CRASH!"),
    ("s_dead", "DEAD END"),
    ("s_goal", "GOAL!"),
    ("s_over", "GAME OVER"),
    ("s_clear", "STAGE CLEAR"),
    ("s_bonus", "DAMAGE BONUS"),
    ("s_score", "SCORE"),
    ("s_allclr", "ALL STAGES CLEAR"),
    ("s_congra", "CONGRATULATIONS"),
    ("s_thanks", "THANK YOU FOR FLYING"),
]


def text_inc(stages):
    L = ["; text.inc: make_data.py が作る（手で直さない）。0 で終わる。文字コードは ASCII（20h〜5Fh）", ""]
    items = list(TEXT)
    for st in stages:
        items.append((f"s_stname{st['no']}", st["name"]))
        items.append((f"s_stsub{st['no']}", st["sub"]))
    for label, text in items:
        for ch in text:
            pr.code_of(ch)
        L.append(f"{label}: DB " + ",".join(f"${ord(c):02X}" for c in text) + ",0    ; " + text)
    return "\n".join(L) + "\n"


# ======================================================================
# 曲（sound.inc の play で鳴らす）。1 音 = DW 半周期のサイクル数, DW 周期の数。休符は DW 0, 16 ミリ秒の回数
# ======================================================================
# ======================================================================
# 音。空を飛ぶ感じに: 曲はドレミソラ（ペンタトニック）で、5 度やオクターブで上がっていく旋律。
# 高い音はうるさいので、曲は E5（659 Hz）まで、BEEP は 700 Hz までにする。
# 曲（sound.inc の play_keys で鳴らす）: 1 音 = DW 半周期のサイクル数, DW 周期の数。休符は DW 0, 16 ミリ秒の回数
# 鳴らすループは 1 周期 = 2 × 半周期 + 34 サイクル（sound.inc の tone）
# ======================================================================
NOTES = {n: 440 * 2 ** ((i - 9) / 12 + o - 4) for o in range(3, 7)
         for i, n0 in enumerate("C C# D D# E F F# G G# A A# B".split()) for n in [f"{n0}{o}"]}
MELODIES = {
    # ステージの始まり（オープニング）: 飛び立って、空へ上がっていく
    "m_open": (0.14, [("C4", 1), ("G4", 1), ("C5", 2), ("D5", 1), ("E5", 3), ("-", 1),
                      ("D5", 1), ("C5", 1), ("A4", 1), ("G4", 2), ("E4", 1), ("G4", 1), ("A4", 1), ("C5", 4)]),
    # ステージクリア（うれしい曲）: 舞い上がる
    "m_clear": (0.11, [("C4", 1), ("D4", 1), ("E4", 1), ("G4", 1), ("A4", 1), ("C5", 2), ("A4", 1), ("C5", 1),
                       ("E5", 5)]),
    # ゲームオーバー（悲しい曲）: ゆっくり落ちていく
    "m_over": (0.20, [("E4", 2), ("D4", 1), ("C4", 2), ("A3", 1), ("G3", 2), ("A3", 6)]),
    # エンディング: 高く遠くへ
    # 難易度の画面（おとなしい曲、繰り返す）: ゆっくり、低めに
    "m_level": (0.19, [("E4", 2), ("G4", 2), ("A4", 4), ("G4", 2), ("E4", 2), ("D4", 4),
                       ("C4", 2), ("D4", 2), ("E4", 2), ("G4", 2), ("D4", 6), ("-", 2),
                       ("E4", 2), ("G4", 2), ("A4", 4), ("C5", 2), ("A4", 2), ("G4", 4),
                       ("E4", 2), ("D4", 2), ("C4", 2), ("D4", 2), ("C4", 6), ("-", 4)]),
    "m_end": (0.13, [("C4", 1), ("E4", 1), ("G4", 1), ("C5", 2), ("D5", 1), ("E5", 2), ("D5", 1), ("C5", 1),
                     ("A4", 1), ("G4", 2), ("A4", 1), ("C5", 1), ("D5", 1), ("E5", 6)]),
}
# なめらかに高さが変わる音（sound.inc の glide）: 始めの高さ、終わりの高さ（Hz）、長さ（秒）
GLIDES = {
    "g_hit": (160, 70, 0.09),       # 当たった: ドゥン（下がる）
    "g_wa": (510, 530, 0.03),       # 矢印が出た: ピ
    "g_wb": (680, 700, 0.03),       # ポッ
    "g_sel": (440, 400, 0.035),     # 難易度を切り替えた: ポッ
}
# 墜落して紙飛行機がくしゃくしゃになる 6 つの形ごとに鳴らす、しおしおと下がっていく音（wilt_tab の順）
WILT = [(470, 400, 0.07), (430, 350, 0.07), (380, 300, 0.08), (330, 250, 0.08), (280, 200, 0.09), (230, 120, 0.20)]


def half(f):
    return round((768000 / f - 34) / 2)


def sound_inc():
    L = ["; sound_data.inc: make_data.py が作る（手で直さない）。曲と、なめらかに高さが変わる音", ""]
    for name, (beat, notes) in MELODIES.items():
        L.append(f"{name}:")
        for n, ln in notes:
            sec = ln * beat
            if n == "-":
                L.append(f"        DW    0,{max(1, round(sec / 0.016))}")
                continue
            f = NOTES[n]
            cyc = max(1, round(f * sec * 0.85))
            L.append(f"        DW    {half(f)},{cyc}           ; {n}")
            L.append(f"        DW    0,{max(1, round(sec * 0.15 / 0.016))}")
        L.append("        DW    $FFFF")
    L.append("; glide: DW 始めの半周期、終わりの半周期、1 周期ごとの変わり方（半周期の差。+ で低く、- で高く）")
    items = list(GLIDES.items()) + [("wilt_tab" if i == 0 else "", w) for i, w in enumerate(WILT)]
    for name, (f0, f1, sec) in items:
        h0, h1 = half(f0), half(f1)
        n = max(1, round(sec * 768000 / (h0 + h1 + 34)))     # 周期の数（平均の周期で割る）
        d = round((h1 - h0) / n) or (1 if h1 > h0 else -1)
        L.append(f"{name + ':' if name else ''}{' ' if name else '        '}DW {h0},{h1},{d & 0xFFFF}    ; {f0} Hz → {f1} Hz、約 {sec * 1000:.0f} ミリ秒")
    return "\n".join(L) + "\n"


def main():
    out("font_s.bin", kfont_small())
    out("title.bin", title_screen())
    out("title_g.bin", title_gray())
    stages = parse_maps()
    write("tables.inc", tables_inc())
    write("maps.inc", maps_inc(stages))
    write("sprites.inc", sprites_inc())
    write("text.inc", text_inc(stages))
    write("sound_data.inc", sound_inc())
    for st in stages:
        print(f"stage {st['no']} {st['name']}: seg {len(st['segs'])}, 正しい道 {st['length']} マス")
    print("ok")


if __name__ == "__main__":
    main()
