; view.inc: マップからトンネルを作って描く（kamihikou.asm から INCLUDE する）
;
; 自分の前に、1 マス（128）おきに NSL 段の「スライス」を置く。スライス k の奥行きは
; z = 256 - ph + 128 × k（ph = マスの中の位置）。どのスライスもマスの区切りにあるので、
; 物や分かれ道の穴はスライスの上に乗る。
;
; 曲がり: スライスごとに、その所の seg のカーブ c を足していく（X += dX + c ÷ 2、dX += c）。
; 最初のスライスまでは表（f2、f1）で奥行き z0 の分だけ曲げる。こうすると ph が 127 から 0 へ
; 戻るときにも絵がずれない。
; 投影: 中心の x = (X - 自分の x) × hx ÷ 256、y = (Y - 自分の y) × hy4 ÷ 1024。
; hx（壁までの幅）と hy4（天井までの高さ × 4）は奥行きの表。
;
; スライスの表（slices、SLSZ バイトずつ）:
SL_SX   EQU   0                 ; 中心の x（相対、符号付き 2 バイト）
SL_SY   EQU   2                 ; 中心の y（相対、2 バイト）
SL_HX   EQU   4                 ; 壁までの幅（ドット）
SL_HY   EQU   5                 ; 天井までの高さ（ドット）
SL_F    EQU   6                 ; 印（下の F_*）
SL_OBJ  EQU   7                 ; 物（DP。F_OBJ のとき）
SL_LX   EQU   10                ; 左の壁の画面の x
SL_RX   EQU   11                ; 右の壁の画面の x
SL_TY   EQU   12                ; 天井の画面の y
SL_BY   EQU   13                ; 床の画面の y
SL_V    EQU   14                ; 上の 4 つが画面の中か（V_*）
SL_HD   EQU   15                ; 穴の向き（1 左、2 右、3 上、4 下）
SLSZ    EQU   16
F_RIB   EQU   $01               ; 枠（4 マスおき）
F_ODD   EQU   $02               ; 奇数のマス（網目の点を互い違いに）
F_HOLEA EQU   $04               ; 分かれ道の穴の手前の縁
F_HOLEM EQU   $08               ; 穴の中ほど
F_HOLEB EQU   $10               ; 穴の奥の縁
F_OBJ   EQU   $20               ; 物がある
F_WALL  EQU   $40               ; 行き止まりの壁
F_GOAL  EQU   $80               ; 出口
F_HOLE  EQU   $1C               ; 穴のどれか
V_L     EQU   $01
V_R     EQU   $02
V_T     EQU   $04
V_B     EQU   $08
LEANT   EQU   0                 ; 分かれ道: 柱のどちら側にいるか（中心から LEANT より向こう）で道が決まる
DOTK    EQU   NEAR                   ; 網目の点を打つスライスの数（奥は打たない）
CSTEP   EQU   4                 ; 四隅の線をつなぐスライスの間
NEAR    EQU   6                 ; これより奥のスライスは 2 マスおき（数を減らして速く）
RIBK    EQU   NEAR                   ; 枠を描くスライスの数（奥は描かない）
DOTTED  EQU   1                 ; これより奥の枠は点線（いまは全部）

; ======================================================================
; スライスを作る: seg をたどり、曲がりを足し、画面の座標にする
; ======================================================================
build:  MV    BA,[seg_off]
        MV    (BP+vt0),BA
        AND   A,$7F
        MV    (BP+vph),A        ; ph
        MV    BA,(BP+vt0)       ; m = off ÷ 128 + 2
        ADD   BA,BA
        EX    A,B
        ADD   A,2
        MV    (BP+vm),A
        MV    A,0               ; z ÷ 8 = (256 - ph) ÷ 8
        SUB   A,(BP+vph)
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        CMP   (BP+vph),0
        JRNZ  build0
        MV    A,32
build0: MV    (BP+vzi),A
        MV    A,0
        MV    [curvy],A
        MV    X,[cur_seg]
        MV    [vseg],X
        CALL  seg_curv
        MV    X,[cur_obj]
        MV    [vobj],X
        MV    A,[gstep]         ; マスの番号（枠と網目の互い違い）
        ADD   A,2
        MV    (BP+vgs),A
        MV    (BP+vk),0
        MV    A,NSL
        MV    [nslice],A
        MV    A,0
        MV    [near_end],A
        MV    X,slices
        MV    [vsl],X
build1: CALL  tick_poll
        MV    X,[vsl]
        MV    A,0
        MV    [X+SL_F],A
        MV    [X+SL_HD],A
        ; ---- seg の終わりか（m と長さを比べる） ----
build2: MV    X,[vseg]
        MV    A,[X]             ; 長さ
        MV    (BP+vt0),A
        SUB   A,(BP+vm)         ; len - m
        JRC   build3            ; m > len
        JRZ   build3            ; m = len
        CMP   A,3
        JRNC  build5            ; 穴より手前
        MV    (BP+vfl),F_HOLEM  ; 1: 穴の中ほど、2: 穴の手前の縁
        CMP   A,1
        JRZ   build2a
        MV    (BP+vfl),F_HOLEA
build2a:
        MV    A,[X+3]           ; 分かれ道があるか
        AND   A,7
        JRZ   build5
        MV    Y,[vsl]
        MV    [Y+SL_HD],A
        MV    A,(BP+vfl)
        MV    [Y+SL_F],A
        JR    build5
build3: JRNZ  build3a           ; m = len なら穴の奥の縁
        MV    A,[X+3]
        AND   A,7
        JRZ   build3a
        MV    Y,[vsl]
        MV    [Y+SL_HD],A
        MV    A,F_HOLEB
        MV    [Y+SL_F],A
build3a:
        CALL  next_of           ; (vnx) = 次の seg（0 行き止まり、1 出口）
        CMP   (BP+vnx+2),0
        JRNZ  build4
        CMP   (BP+vnx+1),0
        JRNZ  build4
        CMP   (BP+vnx),2
        JRNC  build4
        MV    (BP+vfl),F_WALL   ; 行き止まりか出口: このスライスで終わり
        CMP   (BP+vnx),0
        JRZ   build3b
        MV    (BP+vfl),F_GOAL
build3b:
        MV    A,(BP+vt0)
        CMP   (BP+vm),A
        JRZ   build3d
        CMP   (BP+vk),0         ; m > len: いちばん手前のスライスなら、壁はそれより手前
        JRZ   build3c
build3d:                        ; 奥の 2 マスおきのスライスで len を飛び越えたときも、このスライスで終わり
        MV    Y,[vsl]
        MV    A,[Y+SL_F]
        OR    A,(BP+vfl)
        MV    [Y+SL_F],A
        MV    A,(BP+vk)
        INC   A
        MV    [nslice],A
        JR    build5
build3c:
        MV    A,0
        MV    [nslice],A
        MV    A,(BP+vfl)
        MV    [near_end],A
        RET
build4: MV    X,(BP+vnx)        ; 次の seg へ
        MV    [vseg],X
        CALL  seg_curv
        MV    X,[vseg]
        MV    Y,[X+11]
        MV    [vobj],Y
        MV    A,(BP+vm)
        SUB   A,(BP+vt0)
        MV    (BP+vm),A
        JR    build2
        ; ---- 物（マスの番号が m のもの） ----
build5: MV    X,[vobj]
build5a:
        MV    A,[X]
        CMP   (BP+vm),A         ; m - マス
        JRC   build5c           ; まだ先
        JRZ   build5b
        MV    A,4
        ADD   X,A
        JR    build5a
build5b:
        CALL  obj_type          ; この難易度では出ない板は、ないことにする
        JRC   build5c
        MV    Y,[vsl]
        MV    A,[Y+SL_F]
        OR    A,F_OBJ
        MV    [Y+SL_F],A
        MV    [Y+SL_OBJ],X
build5c:
        MV    [vobj],X
        ; ---- 曲がり（seg が変わったときに bcx、bcy を作ってある） ----
        CMP   (BP+vk),0
        JRNZ  build7
        MV    A,(BP+vph)        ; いちばん手前のスライス: 表で曲げる
        MV    X,f2_tab
        ADD   X,A
        MV    A,[X]
        MV    (BP+mb),A
        MV    A,(BP+vcx)
        CALL  mulc
        MV    (BP+vX),BA
        MV    A,(BP+vcy)
        CALL  mulc
        MV    (BP+vY),BA
        MV    A,(BP+vph)
        MV    X,f1_tab
        ADD   X,A
        MV    A,[X]
        MV    (BP+mb),A
        MV    A,(BP+vcx)
        CALL  mulc
        MV    (BP+vdX),BA
        MV    A,(BP+vcy)
        CALL  mulc
        MV    (BP+vdY),BA
        JR    build8
build7: CMP   (BP+vk),NEAR      ; 奥のスライス（2 マスおき）は 2 回曲げる
        JRC   build7a
        CALL  build7a
build7a:
        MV    BA,(BP+vX)        ; X += dX + c ÷ 2、dX += c
        MV    I,(BP+vdX)
        ADD   BA,I
        MV    I,(BP+bcxh)
        ADD   BA,I
        MV    (BP+vX),BA
        MV    BA,(BP+vdX)
        MV    I,(BP+bcx)
        ADD   BA,I
        MV    (BP+vdX),BA
        MV    BA,(BP+vY)
        MV    I,(BP+vdY)
        ADD   BA,I
        MV    I,(BP+bcyh)
        ADD   BA,I
        MV    (BP+vY),BA
        MV    BA,(BP+vdY)
        MV    I,(BP+bcy)
        ADD   BA,I
        MV    (BP+vdY),BA
        CMP   (BP+vk),0         ; 2 回目の呼び出しから戻る（上の CALL build7a）
        JRZ   build8
        CMP   (BP+vk),NEAR
        JRC   build8
        CMP   (BP+vdbl),0
        JRNZ  build8
        MV    (BP+vdbl),1
        RET
        ; ---- 枠と網目の互い違い ----
build8: MV    (BP+vdbl),0
        MV    A,(BP+vgs)        ; このスライスのマスの番号
        MV    (BP+vt0),A
        MV    Y,[vsl]
        MV    A,[Y+SL_F]
        TEST  (BP+vt0),3
        JRNZ  build8a
        OR    A,F_RIB
build8a:
        TEST  (BP+vt0),1
        JRZ   build8b
        OR    A,F_ODD
build8b:
        MV    [Y+SL_F],A
        ; ---- 投影: 幅と高さは奥行きの表（z ÷ 8 = vzi で引く） ----
        MV    A,(BP+vzi)
        MV    X,hx_tab
        ADD   X,A
        MV    A,[X]
        MV    (BP+vhx),A
        MV    (BP+vhx+1),0
        MV    (BP+mb),A
        MV    [Y+SL_HX],A
        MV    A,[X+hy_tab-hx_tab]
        MV    (BP+vhy4),A
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+vhy),A
        MV    (BP+vhy+1),0
        MV    [Y+SL_HY],A
        MV    BA,(BP+vX)        ; x = (X - 自分の x) × hx ÷ 256
        MV    I,[plx]
        SUB   BA,I
        CALL  muls
        MV    (BP+vsx),BA
        MV    [Y+SL_SX],BA
        MV    A,(BP+vhy4)       ; y = (Y - 自分の y) × hy4 ÷ 1024
        MV    (BP+mb),A
        MV    BA,(BP+vY)
        MV    I,[ply]
        SUB   BA,I
        CALL  muls
        CALL  sar_ba
        CALL  sar_ba
        MV    (BP+vsy),BA
        MV    [Y+SL_SY],BA
        ; ---- 壁、天井、床の画面の座標（rel_x、rel_y と同じ計算をここに書く） ----
        MV    (BP+vvis),0
        MV    I,(BP+vhx)
        MV    BA,(BP+vsx)
        SUB   BA,I
        MV    I,CX-VL
        ADD   BA,I
        MV    I,VW
        SUB   BA,I
        JRNC  build9a
        ADD   A,VR+1
        MV    [Y+SL_LX],A
        OR    (BP+vvis),V_L
build9a:
        MV    I,(BP+vhx)
        MV    BA,(BP+vsx)
        ADD   BA,I
        MV    I,CX-VL
        ADD   BA,I
        MV    I,VW
        SUB   BA,I
        JRNC  build9b
        ADD   A,VR+1
        MV    [Y+SL_RX],A
        OR    (BP+vvis),V_R
build9b:
        MV    I,(BP+vhy)
        MV    BA,(BP+vsy)
        SUB   BA,I
        MV    I,CY
        ADD   BA,I
        MV    I,32
        SUB   BA,I
        JRNC  build9c
        ADD   A,32
        MV    [Y+SL_TY],A
        OR    (BP+vvis),V_T
build9c:
        MV    I,(BP+vhy)
        MV    BA,(BP+vsy)
        ADD   BA,I
        MV    I,CY
        ADD   BA,I
        MV    I,32
        SUB   BA,I
        JRNC  build9d
        ADD   A,32
        MV    [Y+SL_BY],A
        OR    (BP+vvis),V_B
build9d:
        MV    A,(BP+vvis)
        MV    [Y+SL_V],A
        ; ---- 次のスライス ----
        INC   (BP+vk)
        MV    A,[nslice]
        CMP   (BP+vk),A
        JRZ   build_end
        INC   (BP+vm)
        INC   (BP+vgs)
        ADD   (BP+vzi),STEP/8
        CMP   (BP+vk),NEAR      ; NEAR 番より奥は 2 マスおき
        JRC   build_next1
        INC   (BP+vm)
        INC   (BP+vgs)
        ADD   (BP+vzi),STEP/8
build_next1:
        MV    X,[vsl]
        MV    A,SLSZ
        ADD   X,A
        MV    [vsl],X
        JP    build1
build_end:
        RET

; X の seg のカーブ: vcx、vcy（1 バイト）、bcx、bcy（2 バイト）、bcxh、bcyh（÷ 2）。カーブがあれば curvy = 1
seg_curv:
        MV    A,[X+2]
        MV    (BP+vcy),A
        MV    A,[X+1]
        MV    (BP+vcx),A
        OR    A,(BP+vcy)
        JRZ   seg_curv1
        MV    A,1
        MV    [curvy],A
seg_curv1:
        MV    A,(BP+vcx)
        CALL  sext
        MV    (BP+bcx),BA
        CALL  sar_ba
        MV    (BP+bcxh),BA
        MV    A,(BP+vcy)
        CALL  sext
        MV    (BP+bcy),BA
        CALL  sar_ba
        MV    (BP+bcyh),BA
        RET

; X の seg の次の seg を (vnx) に（0 = 行き止まり、1 = 出口）。分かれ道は、自分がその側へ
; 寄っていれば曲がる先。まっすぐのない分かれ道で寄っていなければ、行き止まりの壁になる。
next_of:
        MV    A,[X+3]
        AND   A,7
        JRZ   next_of1
        MV    (BP+vd),A
        CALL  lean
        JRNZ  next_of2
        MV    A,[X+3]
        TEST  A,$80
        JRZ   next_of1
        MVP   (BP+vnx),0
        RET
next_of1:
        MVP   (BP+vnx),[X+5]
        RET
next_of2:
        MVP   (BP+vnx),[X+8]
        RET

; (vd) の向き（1 左、2 右、3 上、4 下）へ LEAN より寄っていれば Z = 0。X は変えない
lean:   CMP   (BP+vd),3
        JRNC  lean1
        MV    BA,[plx]
        JR    lean2
lean1:  MV    BA,[ply]
lean2:  TEST  (BP+vd),1
        JRZ   lean3
        MV    I,LEANT            ; 左、上: x + LEAN < 0
        ADD   BA,I
        JR    lean4
lean3:  MV    I,BA              ; 右、下: LEAN - x < 0
        MV    BA,LEANT
        SUB   BA,I
lean4:  MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        RET

; BA = A を符号付きで広げたもの
sext:   MV    (BP+tq),A
        MV    A,0
        TEST  (BP+tq),$80
        JRZ   sext1
        MV    A,$FF
sext1:  MV    (BP+tq+1),A
        MV    BA,(BP+tq)
        RET

; BA を符号付きで 1 ビット右へ
sar_ba: EX    A,B
        RC
        TEST  A,$80
        JRZ   sar_ba1
        SC
sar_ba1:
        SHR   A
        EX    A,B
        SHR   A
        RET

; ======================================================================
; 描く
; ======================================================================
render: CALL  clear_view
        MV    A,[nslice]
        CMP   A,0
        JRNZ  render1
        JP    draw_near_end
render1:
        CALL  draw_corners
        CALL  draw_ribs
        CALL  draw_dots
        CALL  draw_forks
        CALL  draw_end
        JP    draw_objs

; トンネルの所（x = VL〜VR、4 行）を消す。内部 RAM の ZERO（32 バイトの 0）を写す
clear_view:
        MV    Y,screen+VL
        MV    (BP+cnt),4
clear_view1:
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,16
        MVL   [Y++],(ZERO)
        MV    BA,240-VW
        ADD   Y,BA
        DEC   (BP+cnt)
        JRNZ  clear_view1
        RET

; X = (vp) = スライス (vk) の所
slice_k:
        MV    A,(BP+vk)
        SWAP  A                 ; × 16（vk は 15 まで）
        MV    X,slices
        ADD   X,A
        MV    (BP+vp),X
        RET

; X のスライスの角 (vc)（ビット 0 右、ビット 1 下）の画面の座標を (qx)、(qy) に。画面の外なら C = 1
cpt:    MV    A,[X+SL_V]
        MV    (BP+vt2),A
        TEST  (BP+vc),1
        JRNZ  cpt1
        TEST  (BP+vt2),V_L
        JRZ   cpt_no
        MV    A,[X+SL_LX]
        JR    cpt2
cpt1:   TEST  (BP+vt2),V_R
        JRZ   cpt_no
        MV    A,[X+SL_RX]
cpt2:   MV    (BP+qx),A
        TEST  (BP+vc),2
        JRNZ  cpt3
        TEST  (BP+vt2),V_T
        JRZ   cpt_no
        MV    A,[X+SL_TY]
        JR    cpt4
cpt3:   TEST  (BP+vt2),V_B
        JRZ   cpt_no
        MV    A,[X+SL_BY]
cpt4:   MV    (BP+qy),A
        RC
        RET
cpt_no: SC
        RET

; X のスライスの角 (vc) の相対の座標を (ux)、(uy) に
crel:   MV    A,[X+SL_HX]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        TEST  (BP+vc),1
        JRNZ  crel1
        SUB   BA,I
        JR    crel2
crel1:  ADD   BA,I
crel2:  MV    (BP+ux),BA
        MV    A,[X+SL_HY]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SY]
        TEST  (BP+vc),2
        JRNZ  crel3
        SUB   BA,I
        JR    crel4
crel3:  ADD   BA,I
crel4:  MV    (BP+uy),BA
        RET

; ---- 四隅の線 ----
; 奥のスライスから手前へ CSTEP おきにつなぐ（1 つずつつなぐと線の数が多く、重い。間をあけても
; カーブの形は見える）。いちばん手前の線（0 番のスライスまで）は、そのまま画面の外までのばす。
; 見えている所にカーブがなければ（curvy = 0）、奥から 0 番まで 1 本で引く。
; 線の向きはスライスの表の相対の座標の差から出し、始めの点は画面の中にあるほうの角にする。
draw_corners:
        MV    (BP+vc),0
dc1:    CALL  tick_poll
        MV    A,[nslice]
        DEC   A
        MV    (BP+vk),A
        JPZ   dc_one
dc2:    MV    A,0               ; q = 手前（カーブがなければ 0、あれば k - 3）
        CMP   [curvy],0
        JRZ   dc3
        MV    A,(BP+vk)
        SUB   A,CSTEP
        JRNC  dc3
        MV    A,0
dc3:    MV    (BP+cnt2),A
        SWAP  A
        MV    Y,slices
        ADD   Y,A
        MV    (BP+vt1),Y        ; q の所
        CALL  slice_k           ; X = p（奥）
        CALL  cdelta            ; (ux, uy) = q の角 - p の角
        CALL  cpt               ; p の角が画面の中なら p から
        JRC   dc5
        MV    A,(BP+qx)
        MV    (BP+lx0),A
        MV    A,(BP+qy)
        MV    (BP+ly0),A
        CALL  dc_vec            ; (ldx, ldy) = (ux, uy)。0 番までなら × 8
        CALL  line
        JR    dc8
dc5:    MV    X,(BP+vt1)        ; p が外: q の角が中なら、q から p へ（0 番なら q から外へも）
        CALL  cpt
        JRC   dc8
        MV    A,(BP+qx)
        MV    (BP+lx0),A
        MV    A,(BP+qy)
        MV    (BP+ly0),A
        MV    BA,0
        MV    I,(BP+ux)
        SUB   BA,I
        MV    (BP+ldx),BA
        MV    BA,0
        MV    I,(BP+uy)
        SUB   BA,I
        MV    (BP+ldy),BA
        CALL  line
        CMP   (BP+cnt2),0
        JRNZ  dc8
        CALL  dc_vec
        CALL  line
dc8:    MV    A,(BP+cnt2)
        MV    (BP+vk),A
        CMP   A,0
        JRNZ  dc2
dc9:    INC   (BP+vc)
        CMP   (BP+vc),4
        JPNZ  dc1
        RET
; (ldx, ldy) = (ux, uy)。q が 0 番なら × 8（画面の外までのばす）
dc_vec: MV    BA,(BP+ux)
        MV    (BP+ldx),BA
        MV    BA,(BP+uy)
        MV    (BP+ldy),BA
        CMP   (BP+cnt2),0
        JRNZ  dc_vec1
        MV    BA,(BP+ldx)
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,BA
        MV    (BP+ldx),BA
        MV    BA,(BP+ldy)
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,BA
        MV    (BP+ldy),BA
dc_vec1:
        RET
; 角 (vc) の差: (ux, uy) = q の角 - p の角（X = p、(vt1) = q）
; x の差 = (q の中心 - p の中心) ± (q の幅 - p の幅)（右の角は +、左は -）。y も同じ
cdelta: MV    Y,(BP+vt1)
        MV    BA,[Y+SL_SX]
        MV    I,[X+SL_SX]
        SUB   BA,I
        MV    (BP+ux),BA
        MV    A,[X+SL_HX]
        MV    (BP+tq),A
        MV    A,[Y+SL_HX]
        SUB   A,(BP+tq)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+ux)
        TEST  (BP+vc),1
        JRNZ  cdelta1
        SUB   BA,I
        JR    cdelta2
cdelta1:
        ADD   BA,I
cdelta2:
        MV    (BP+ux),BA
        MV    BA,[Y+SL_SY]
        MV    I,[X+SL_SY]
        SUB   BA,I
        MV    (BP+uy),BA
        MV    A,[X+SL_HY]
        MV    (BP+tq),A
        MV    A,[Y+SL_HY]
        SUB   A,(BP+tq)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+uy)
        TEST  (BP+vc),2
        JRNZ  cdelta3
        SUB   BA,I
        JR    cdelta4
cdelta3:
        ADD   BA,I
cdelta4:
        MV    (BP+uy),BA
        RET
; スライスが 1 つだけ: 角から、中心と逆の向きへ画面の外まで
dc_one: MV    X,slices
        CALL  cpt
        JRC   dc9
        CALL  crel
        MV    BA,[slices+SL_SX]
        MV    (BP+ax),BA
        MV    BA,[slices+SL_SY]
        MV    (BP+ay),BA
        MV    BA,(BP+ux)
        MV    (BP+bx),BA
        MV    BA,(BP+uy)
        MV    (BP+by),BA
        CALL  ext_b
        MV    BA,(BP+ux)
        MV    (BP+ax),BA
        MV    BA,(BP+uy)
        MV    (BP+ay),BA
        CALL  seg_line
        JR    dc9
; b = a + (b - a) × 8
ext_b:  MV    BA,(BP+bx)
        MV    I,(BP+ax)
        SUB   BA,I
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,I
        MV    (BP+bx),BA
        MV    BA,(BP+by)
        MV    I,(BP+ay)
        SUB   BA,I
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,I
        MV    (BP+by),BA
        RET

; X のスライスの四角を (rx0)〜(ry1) に。幅と高さは (vt0)/(vt1) の割合を引いた分（下の rect_frac）
slice_rect:
        MV    A,[X+SL_HX]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        SUB   BA,I
        MV    (BP+rx0),BA
        MV    BA,[X+SL_SX]
        ADD   BA,I
        MV    (BP+rx1),BA
        MV    A,[X+SL_HY]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SY]
        SUB   BA,I
        MV    (BP+ry0),BA
        MV    BA,[X+SL_SY]
        ADD   BA,I
        MV    (BP+ry1),BA
        RET

; 実線か点線か: k（vk）が DOTTED より奥なら点線
set_dash:
        MV    (BP+hdot),0
        MV    (BP+vpat),$FF
        CMP   (BP+vk),DOTTED
        JRC   set_dash1
        MV    (BP+hdot),1
        MV    (BP+vpat),$55
set_dash1:
        RET

; ---- 枠（4 マスおき） ----
draw_ribs:
        MV    (BP+vk),1         ; いちばん手前（画面の縁に近い）は描かない
        MV    A,[nslice]
        CMP   A,2
        JRC   draw_ribs3
draw_ribs1:
        CALL  slice_k
        MV    A,[X+SL_F]
        TEST  A,F_RIB
        JRZ   draw_ribs2
        CALL  slice_rect
        CALL  set_dash
        CALL  rect
draw_ribs2:
        INC   (BP+vk)
        CMP   (BP+vk),RIBK
        JRZ   draw_ribs3
        MV    A,[nslice]
        CMP   (BP+vk),A
        JRNZ  draw_ribs1
draw_ribs3:
        RET

; ---- 網目の点: 床と天井は、マスごとに互い違いに（中心 ± 幅 / 2 と真ん中）。壁は 2 マスおきに真ん中 ----
draw_dots:
        MV    (BP+vk),0
draw_dots1:
        CALL  tick_poll
        CALL  slice_k
        MV    A,[X+SL_V]
        MV    (BP+vvis),A
        MV    A,[X+SL_F]
        TEST  A,F_ODD
        JRNZ  draw_dots5
        ; 偶数: 床と天井の x = 中心 ± 幅 / 2、壁の真ん中
        MV    A,[X+SL_HX]
        RC
        SHR   A
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        SUB   BA,I
        CALL  dot_fc
        MV    X,(BP+vp)
        MV    A,[X+SL_HX]
        RC
        SHR   A
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        ADD   BA,I
        CALL  dot_fc
        MV    X,(BP+vp)
        MV    BA,[X+SL_SY]      ; 壁は真ん中の高さ
        CALL  dot_w
        JR    draw_dots9
draw_dots5:                     ; 奇数: 床と天井の真ん中
        MV    BA,[X+SL_SX]
        CALL  dot_fc
draw_dots9:
        INC   (BP+vk)
        MV    A,[nslice]
        CMP   (BP+vk),A
        JRZ   draw_dots10
        CMP   (BP+vk),DOTK
        JRNZ  draw_dots1
draw_dots10:
        RET

; 床と天井の点: BA = 相対の x
dot_fc: CALL  rel_x
        JRC   dot_fc9
        MV    (BP+qx),A
        MV    X,(BP+vp)
        TEST  (BP+vvis),V_B
        JRZ   dot_fc1
        MV    A,[X+SL_BY]
        MV    (BP+qy),A
        CALL  pset
        MV    X,(BP+vp)
dot_fc1:
        TEST  (BP+vvis),V_T
        JRZ   dot_fc9
        MV    A,[X+SL_TY]
        MV    (BP+qy),A
        CALL  pset
dot_fc9:
        RET

; 壁の点: BA = 相対の y
dot_w:  CALL  rel_y
        JRC   dot_w9
        MV    (BP+qy),A
        MV    X,(BP+vp)
        TEST  (BP+vvis),V_L
        JRZ   dot_w1
        MV    A,[X+SL_LX]
        MV    (BP+qx),A
        CALL  pset
        MV    X,(BP+vp)
dot_w1: TEST  (BP+vvis),V_R
        JRZ   dot_w9
        MV    A,[X+SL_RX]
        MV    (BP+qx),A
        CALL  pset
dot_w9: RET

; ---- Y 字の分かれ道 ----
; 分かれ目（F_HOLEB のスライス B、seg の終わり）に柱を立て、手前（2 つ手前のスライス A）から柱へ
; 床と天井の真ん中に線（Y の幹）、柱から奥（2 つ奥のスライス C）へ開く線（Y の腕）を引く。
; 上下の分かれ道は、柱が横になり、幹と腕は左右の壁に引く。
; 線の端は「中心 + (kx × 幅, ky × 高さ)」で表す（kx、ky は -1、0、1）。
FK_A    EQU   0                 ; 表の 1 バイト目: 相手のスライス（A = 手前、C = 奥）
FK_C    EQU   1
fork_lr:                        ; 左右の分かれ道: 相手、B の kx、ky、相手の kx、ky
        DB    FK_A, 0,1,    0,1
        DB    FK_A, 0,$FF,  0,$FF
        DB    FK_C, 0,1,    $FF,1
        DB    FK_C, 0,1,    1,1
        DB    FK_C, 0,$FF,  $FF,$FF
        DB    FK_C, 0,$FF,  1,$FF
fork_ud:                        ; 上下の分かれ道
        DB    FK_A, $FF,0,  $FF,0
        DB    FK_A, 1,0,    1,0
        DB    FK_C, $FF,0,  $FF,$FF
        DB    FK_C, $FF,0,  $FF,1
        DB    FK_C, 1,0,    1,$FF
        DB    FK_C, 1,0,    1,1

draw_forks:
        MV    (BP+vk),0
draw_forks1:
        CALL  slice_k
        MV    A,[X+SL_F]
        TEST  A,F_HOLEB
        JRZ   draw_forks8
        MV    A,[X+SL_HD]
        MV    (BP+vd),A
        CALL  fork_one
draw_forks8:
        INC   (BP+vk)
        MV    A,[nslice]
        CMP   (BP+vk),A
        JRNZ  draw_forks1
        RET

; スライス (vk) = B の分かれ目を描く。(vd) = 向き
fork_one:
        CALL  tick_poll
        MV    X,(BP+vp)
        MV    (BP+fB),X
        CALL  solid
        ; 柱: 左右なら縦（幅 ÷ 8 + 1 の太さ）、上下なら横（高さ ÷ 4 + 1 の太さ）
        MV    A,[X+SL_HX]
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        MV    (BP+vt1),A
        CMP   (BP+vd),3
        JRNC  fork_one1
        MV    A,(BP+vt0)
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt0),A
        JR    fork_one2
fork_one1:
        MV    A,(BP+vt1)
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt1),A
fork_one2:
        CALL  srect
        CALL  rect
        CMP   (BP+vd),3         ; 上下の柱は内側にもう 1 つ枠（太く見せる）
        JRC   fork_one2a
        MV    X,(BP+fB)
        CMP   (BP+vt1),2
        JRC   fork_one2b
        DEC   (BP+vt1)
        CALL  srect
        CALL  rect
        JR    fork_one2b
fork_one2a:
        CALL  fill_cols         ; 左右の柱は中を塗る
fork_one2b:
        ; 相手のスライス A（vk - 2）と C（vk + 2）。ないときは 0
        MVP   (BP+fA),0
        MVP   (BP+fC),0
        MV    A,(BP+vk)
        SUB   A,2
        JRC   fork_one3
        SWAP  A
        MV    X,slices
        ADD   X,A
        MV    (BP+fA),X
fork_one3:
        MV    A,(BP+vk)
        ADD   A,2
        MV    (BP+tq),A
        MV    A,[nslice]
        CMP   (BP+tq),A
        JRNC  fork_one4
        MV    A,(BP+tq)
        SWAP  A
        MV    X,slices
        ADD   X,A
        MV    (BP+fC),X
fork_one4:
        MV    X,fork_lr
        CMP   (BP+vd),3
        JRC   fork_one5
        MV    X,fork_ud
fork_one5:
        MV    (BP+fptr),X
        MV    (BP+fcnt),6
fork_one6:
        MV    X,(BP+fptr)       ; 相手のスライスがなければ飛ばす
        MV    A,[X]
        MV    Y,(BP+fA)
        CMP   A,FK_A
        JRZ   fork_one7
        MV    Y,(BP+fC)
fork_one7:
        MV    (BP+vt1),Y
        CMP   (BP+vt1+2),0
        JRZ   fork_one9
        MV    A,[X+1]           ; B の点 → a
        MV    (BP+kxv),A
        MV    A,[X+2]
        MV    (BP+kyv),A
        MV    X,(BP+fB)
        CALL  spt
        MV    BA,(BP+ux)
        MV    (BP+ax),BA
        MV    BA,(BP+uy)
        MV    (BP+ay),BA
        MV    X,(BP+fptr)       ; 相手の点 → b
        MV    A,[X+3]
        MV    (BP+kxv),A
        MV    A,[X+4]
        MV    (BP+kyv),A
        MV    X,(BP+vt1)
        CALL  spt
        MV    BA,(BP+ux)
        MV    (BP+bx),BA
        MV    BA,(BP+uy)
        MV    (BP+by),BA
        CALL  seg_line
fork_one9:
        MV    X,(BP+fptr)
        MV    A,5
        ADD   X,A
        MV    (BP+fptr),X
        DEC   (BP+fcnt)
        JRNZ  fork_one6
        RET

; (rx0)〜(ry1) の四角の中を、縦線を並べて塗る（細い四角用）
fill_cols:
        MV    BA,(BP+rx0)
        CALL  clamp_x
        CMP   (BP+side),2
        JRZ   fill_cols9
        MV    (BP+qx),A
        MV    BA,(BP+rx1)
        CALL  clamp_x
        CMP   (BP+side),1
        JRZ   fill_cols9
        MV    (BP+qx2),A
        MV    BA,(BP+ry0)
        CALL  clamp_y
        CMP   (BP+side),2
        JRZ   fill_cols9
        MV    (BP+qy),A
        MV    BA,(BP+ry1)
        CALL  clamp_y
        CMP   (BP+side),1
        JRZ   fill_cols9
        MV    (BP+qy2),A
fill_cols1:
        CALL  vline
        MV    A,(BP+qx)
        CMP   (BP+qx2),A
        JRZ   fill_cols9
        INC   (BP+qx)
        JR    fill_cols1
fill_cols9:
        RET

; X のスライスの点 (ux, uy) = 中心 + (kx × 幅, ky × 高さ)。(kxv)、(kyv) = 0、1、FFh（-1）
spt:    MV    A,[X+SL_HX]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        CMP   (BP+kxv),0
        JRZ   spt2
        CMP   (BP+kxv),1
        JRNZ  spt1
        ADD   BA,I
        JR    spt2
spt1:   SUB   BA,I
spt2:   MV    (BP+ux),BA
        MV    A,[X+SL_HY]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SY]
        CMP   (BP+kyv),0
        JRZ   spt4
        CMP   (BP+kyv),1
        JRNZ  spt3
        ADD   BA,I
        JR    spt4
spt3:   SUB   BA,I
spt4:   MV    (BP+uy),BA
        RET
