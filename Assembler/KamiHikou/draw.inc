; draw.inc: 仮想画面に点、線、四角を描く。かけ算（kamihikou.asm から INCLUDE する）
;
; 仮想画面 screen は 240 × 32 ドット。行（8 ドット）× 240 + x、ビット 0 が上。
; 画面の座標は x = 0〜239、y = 0〜31。描くのはトンネルの所（x = VL〜VR）だけ。
; トンネルの計算は「中心からの相対の座標」（符号付き 2 バイト、中心は CX、CY）で行い、
; 描く直前に画面の座標にする（rel_x、rel_y、clamp_x、clamp_y）。
; 速さのために、線のループは命令を書き換えて使う（INC X / DEC X、ROL / ROR、ADD X,I / SUB X,I）。

OP_INCX EQU   $6C               ; INC X（2 バイト目は 04h で共通）
OP_DECX EQU   $7C               ; DEC X
OP_ROL  EQU   $E7               ; ROL (n)
OP_ROR  EQU   $E5               ; ROR (n)
OP_ADDXI EQU  $45               ; ADD X,I（2 バイト目は 43h で共通）
OP_SUBXI EQU  $4D               ; SUB X,I

; ---- 点: (qx)、(qy) に点を打つ（範囲は確かめない）。X、Y が変わる ----
pset:   MV    A,(BP+qy)
        ADD   A,A
        ADD   A,A
        ADD   A,A
        MV    Y,ytab
        ADD   Y,A
        MV    X,[Y++]
        MV    A,[Y]
        MV    (BP+msk),A
        MV    A,(BP+qx)
        ADD   X,A
        MV    A,[X]
        OR    A,(BP+msk)
        MV    [X],A
        RET

; ---- 相対の座標 → 画面の座標 ----
; rel_x: BA = 中心からの x（符号付き）→ A = 画面の x。トンネルの所の外なら C = 1
rel_x:  MV    I,CX-VL
        ADD   BA,I
        MV    I,VW
        SUB   BA,I
        JRNC  rel_out
        ADD   A,VR+1
        RC
        RET
rel_out:
        SC
        RET
; rel_y: BA = 中心からの y（符号付き）→ A = 画面の y（0〜31）。外なら C = 1
rel_y:  MV    I,CY
        ADD   BA,I
        MV    I,32
        SUB   BA,I
        JRNC  rel_out
        ADD   A,32
        RC
        RET

; clamp_x: BA = 中心からの x → A = 画面の x（VL〜VR に寄せる）。(side) = 0 中、1 左の外、2 右の外
clamp_x:
        MV    I,CX-VL
        ADD   BA,I
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRNZ  clamp_x1
        MV    I,VW
        SUB   BA,I
        JRNC  clamp_x2
        ADD   A,VR+1
        MV    (BP+side),0
        RET
clamp_x1:
        MV    A,VL
        MV    (BP+side),1
        RET
clamp_x2:
        MV    A,VR
        MV    (BP+side),2
        RET
; clamp_y: BA = 中心からの y → A = 画面の y（0〜31 に寄せる）。(side) = 0 中、1 上の外、2 下の外
clamp_y:
        MV    I,CY
        ADD   BA,I
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRNZ  clamp_y1
        MV    I,32
        SUB   BA,I
        JRNC  clamp_y2
        ADD   A,32
        MV    (BP+side),0
        RET
clamp_y1:
        MV    A,0
        MV    (BP+side),1
        RET
clamp_y2:
        MV    A,31
        MV    (BP+side),2
        RET

; ---- 横線: (qx)〜(qx2)、(qy)（画面の座標、qx ≦ qx2）。(hdot) = 0 実線、1 点線 ----
hline:  MV    A,(BP+qy)
        ADD   A,A
        ADD   A,A
        ADD   A,A
        MV    Y,ytab
        ADD   Y,A
        MV    X,[Y++]
        MV    A,[Y]
        MV    (BP+msk),A
        MV    A,(BP+qx)
        ADD   X,A
        MV    A,(BP+qx2)
        SUB   A,(BP+qx)
        INC   A
        MV    (BP+cnt),A
        CMP   (BP+hdot),0
        JRNZ  hline_d
        TEST  A,1               ; 奇数なら 1 つ先に
        JRZ   hline2
        MV    A,[X]
        OR    A,(BP+msk)
        MV    [X++],A
        DEC   (BP+cnt)
        JRZ   hline9
hline2: RC
        SHR   (BP+cnt)          ; 2 つずつ
hline1: MV    A,[X]
        OR    A,(BP+msk)
        MV    [X++],A
        MV    A,[X]
        OR    A,(BP+msk)
        MV    [X++],A
        DEC   (BP+cnt)
        JRNZ  hline1
hline9: RET
hline_d:                        ; 点線: x が偶数の所だけ。点の数 = (長さ + 1) ÷ 2（奇数から始まるときは 1 つ右から）
        TEST  (BP+qx),1
        JRZ   hline_d0
        INC   X
        DEC   (BP+cnt)
        JRZ   hline9
hline_d0:
        MV    A,(BP+cnt)
        INC   A
        RC
        SHR   A
        MV    (BP+cnt),A
        MV    IL,(BP+cnt)
hline_d1:
        MV    A,[X]
        OR    A,(BP+msk)
        MV    [X++],A
        INC   X
        DEC   IL
        JRNZ  hline_d1
        RET

; ---- 縦線: x = (qx)、y = (qy)〜(qy2)（画面の座標、qy ≦ qy2）。(vpat) = 模様（FFh 実線、55h 点線） ----
vline:  MV    A,(BP+qy)
        ADD   A,A
        ADD   A,A
        ADD   A,A
        MV    Y,ytab
        ADD   Y,A
        MV    X,[Y]
        MV    A,(BP+qx)
        ADD   X,A
        MV    A,(BP+qy)
        AND   A,7
        MV    Y,top_mask
        ADD   Y,A
        MV    A,[Y]
        MV    (BP+msk),A        ; いまの行の形
        MV    A,(BP+qy2)
        AND   A,7
        MV    Y,bot_mask
        ADD   Y,A
        MV    A,[Y]
        MV    (BP+msk2),A       ; 最後の行の形
        MV    A,(BP+qy2)        ; 行の数 - 1
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+cnt),A
        MV    A,(BP+qy)
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        SUB   (BP+cnt),A
        MV    I,240
vline1: CMP   (BP+cnt),0
        JRNZ  vline2
        MV    A,(BP+msk2)       ; 最後の行
        AND   (BP+msk),A
vline2: MV    A,(BP+msk)
        AND   A,(BP+vpat)
        MV    (BP+msk),A
        MV    A,[X]
        OR    A,(BP+msk)
        MV    [X],A
        CMP   (BP+cnt),0
        JRZ   vline9
        DEC   (BP+cnt)
        ADD   X,I
        MV    (BP+msk),$FF
        JR    vline1
vline9: RET

top_mask: DB  $FF,$FE,$FC,$F8,$F0,$E0,$C0,$80
bot_mask: DB  $01,$03,$07,$0F,$1F,$3F,$7F,$FF

; ---- 四角（相対の座標）: (rx0)〜(rx1)、(ry0)〜(ry1)。はみ出す所は描かない ----
; (hdot) と (vpat) で実線か点線か
rect:   MV    BA,(BP+rx0)       ; 横の範囲を画面に寄せる
        CALL  clamp_x
        CMP   (BP+side),2       ; 左の辺が右の外: 描かない
        JRZ   rect9
        MV    (BP+qx),A
        MV    A,(BP+side)
        MV    (BP+rsl),A
        MV    BA,(BP+rx1)
        CALL  clamp_x
        CMP   (BP+side),1
        JRZ   rect9
        MV    (BP+qx2),A
        MV    A,(BP+side)
        MV    (BP+rsr),A
        MV    BA,(BP+ry0)       ; 上の辺
        CALL  rel_y
        JRC   rect1
        MV    (BP+qy),A
        CALL  hline
rect1:  MV    BA,(BP+ry1)       ; 下の辺
        CALL  rel_y
        JRC   rect2
        MV    (BP+qy),A
        CALL  hline
rect2:  MV    BA,(BP+ry0)       ; 縦の範囲
        CALL  clamp_y
        CMP   (BP+side),2
        JRZ   rect9
        MV    (BP+qy),A
        MV    BA,(BP+ry1)
        CALL  clamp_y
        CMP   (BP+side),1
        JRZ   rect9
        MV    (BP+qy2),A
        CMP   (BP+rsl),0        ; 左の辺
        JRNZ  rect3
        CALL  vline
rect3:  CMP   (BP+rsr),0        ; 右の辺
        JRNZ  rect9
        MV    A,(BP+qx2)
        MV    (BP+qx),A
        CALL  vline
rect9:  RET

; ---- 網かけ（相対の座標）: (rx0)〜(rx1)、(ry0)〜(ry1) の中に、x + y が偶数の点を打つ（市松模様） ----
; 白黒の画面で灰色に見せる。はみ出す所は描かない。行ごとに、縦 8 ドットのバイトへ 55h か AAh を OR する
fill_half:
        MV    BA,(BP+rx0)
        CALL  clamp_x
        CMP   (BP+side),2
        JRZ   fill_half9
        MV    (BP+qx),A
        MV    BA,(BP+rx1)
        CALL  clamp_x
        CMP   (BP+side),1
        JRZ   fill_half9
        MV    (BP+qx2),A
        MV    BA,(BP+ry0)
        CALL  clamp_y
        CMP   (BP+side),2
        JRZ   fill_half9
        MV    (BP+qy),A
        MV    BA,(BP+ry1)
        CALL  clamp_y
        CMP   (BP+side),1
        JRZ   fill_half9
        MV    (BP+qy2),A
        MV    A,(BP+qy)         ; いまの行の形（上の端）
        AND   A,7
        MV    Y,top_mask
        ADD   Y,A
        MV    A,[Y]
        MV    (BP+msk),A
        MV    A,(BP+qy)         ; 行の数 - 1
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+rows),A       ; いまの行
        MV    A,(BP+qy2)
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+lx0),A        ; 最後の行
fill_half1:
        CALL  tick_poll
        MV    A,(BP+rows)       ; 最後の行なら下の端の形も
        CMP   (BP+lx0),A
        JRNZ  fill_half2
        MV    A,(BP+qy2)
        AND   A,7
        MV    Y,bot_mask
        ADD   Y,A
        MV    A,[Y]
        AND   (BP+msk),A
fill_half2:
        MV    A,(BP+msk)        ; 偶数の x の形、奇数の x の形
        AND   A,$55
        MV    (BP+msk2),A
        MV    A,(BP+msk)
        AND   A,$AA
        MV    (BP+err),A
        TEST  (BP+qx),1         ; 始めの x が奇数なら入れ替える
        JRZ   fill_half3
        MV    A,(BP+msk2)
        EX    A,B
        MV    A,(BP+err)
        MV    (BP+msk2),A
        EX    A,B
        MV    (BP+err),A
fill_half3:
        MV    A,(BP+rows)       ; X = その行の qx
        SWAP  A
        ADD   A,A
        ADD   A,A               ; × 64 = ytab の 1 行分
        MV    Y,ytab
        ADD   Y,A
        MV    X,[Y]
        MV    A,(BP+qx)
        ADD   X,A
        MV    A,(BP+qx2)
        SUB   A,(BP+qx)
        INC   A
        MV    (BP+cnt),A
fill_half4:
        MV    A,[X]
        OR    A,(BP+msk2)
        MV    [X++],A
        DEC   (BP+cnt)
        JRZ   fill_half5
        MV    A,[X]
        OR    A,(BP+err)
        MV    [X++],A
        DEC   (BP+cnt)
        JRNZ  fill_half4
fill_half5:
        MV    (BP+msk),$FF
        MV    A,(BP+rows)
        CMP   (BP+lx0),A
        JRZ   fill_half9
        INC   (BP+rows)
        JR    fill_half1
fill_half9:
        RET

; ---- 線（相対の座標）: (ax,ay) から (bx,by) へ。始めの点が外なら、終わりの点から逆に引く ----
; どちらも外なら描かない。外へ出たところで止まる。
seg_line:
        MV    BA,(BP+ax)
        CALL  rel_x
        JRC   seg_line5
        MV    (BP+lx0),A
        MV    BA,(BP+ay)
        CALL  rel_y
        JRC   seg_line5
        MV    (BP+ly0),A
        MV    BA,(BP+bx)        ; ldx = bx - ax
        MV    I,(BP+ax)
        SUB   BA,I
        MV    (BP+ldx),BA
        MV    BA,(BP+by)
        MV    I,(BP+ay)
        SUB   BA,I
        MV    (BP+ldy),BA
        JP    line
seg_line5:                      ; 終わりの点から
        MV    BA,(BP+bx)
        CALL  rel_x
        JRC   seg_line9
        MV    (BP+lx0),A
        MV    BA,(BP+by)
        CALL  rel_y
        JRC   seg_line9
        MV    (BP+ly0),A
        MV    BA,(BP+ax)
        MV    I,(BP+bx)
        SUB   BA,I
        MV    (BP+ldx),BA
        MV    BA,(BP+ay)
        MV    I,(BP+by)
        SUB   BA,I
        MV    (BP+ldy),BA
        JP    line
seg_line9:
        RET

; ---- 線（画面の座標）: (lx0)、(ly0) から (ldx)、(ldy)（符号付き 2 バイト）だけ。外へ出たら止まる ----
; 始めの点はトンネルの所の中にあること。長さが 255 を越えるときは、向きを保って半分にしていく。
line:   MV    (BP+lfl),0        ; ビット 0 = 左へ、ビット 1 = 上へ
        MV    BA,(BP+ldx)
        TEST  (BP+ldx+1),$80
        JRZ   line1
        MV    I,BA
        MV    BA,0
        SUB   BA,I
        MV    (BP+ldx),BA
        MV    (BP+lfl),1
line1:  MV    BA,(BP+ldy)
        TEST  (BP+ldy+1),$80
        JRZ   line2
        MV    I,BA
        MV    BA,0
        SUB   BA,I
        MV    (BP+ldy),BA
        OR    (BP+lfl),2
line2:  MV    A,(BP+ldx+1)      ; 255 を越えれば半分に
        OR    A,(BP+ldy+1)
        JRZ   line3
        RC
        SHR   (BP+ldx+1)
        SHR   (BP+ldx)
        RC
        SHR   (BP+ldy+1)
        SHR   (BP+ldy)
        JR    line2
line3:  MV    A,(BP+lfl)        ; 向きが前の線と違うときだけ命令を書き換える
        CMP   (BP+lcur),A
        JRZ   line4
        CALL  line_patch
line4:  MV    A,(BP+ly0)        ; 始めの点のアドレス、形、行を越えられる回数（ytab）
        ADD   A,A
        ADD   A,A
        ADD   A,A
        MV    Y,ytab
        ADD   Y,A
        MV    X,[Y++]
        MV    A,[Y++]
        MV    (BP+msk),A
        TEST  (BP+lfl),2
        JRZ   line4a
        INC   Y
line4a: MV    A,[Y]
        MV    (BP+rows),A
        MV    A,(BP+lx0)
        ADD   X,A
        TEST  (BP+lfl),1        ; 横に動ける点の数（始めの点を含む）
        JRNZ  line4b
        MV    A,VR+1
        SUB   A,(BP+lx0)
        JR    line4c
line4b: MV    A,(BP+lx0)
        SUB   A,VL-1
line4c: MV    (BP+xl),A
        MV    I,240
        MV    A,(BP+ldy)
        CMP   (BP+ldx),A
        JRC   line_y
        ; 横に長い線: 点の数 = min(|dx| + 1, xl)
        ; 右へ: MV A,[X] と MV [X++],A。左へ: MV A,[--X] と MV [X],A（X は始めの点 + 1 から）
        MV    [lx_sub+2],A      ; err -= |dy|
        TEST  (BP+lfl),1
        JRZ   line5
        INC   X
line5:  MV    A,(BP+ldx)
        MV    [lx_add+2],A      ; err += |dx|
        RC
        SHR   A
        MV    (BP+err),A
        MV    A,(BP+ldx)
        INC   A
        JRNZ  line6
        DEC   A
line6:  CMP   (BP+xl),A
        JRNC  line7
        MV    A,(BP+xl)
line7:  MV    (BP+cnt),A
lx:
lx_rd:  MV    A,[X]
        OR    A,(BP+msk)
lx_wr:  MV    [X++],A
        DEC   (BP+cnt)
        JRZ   lx9
lx_sub: SUB   (BP+err),0
        JRNC  lx
lx_add: ADD   (BP+err),0
lx_ys:  ROL   (BP+msk)
        JRNC  lx
lx_rs:  ADD   X,I
        DEC   (BP+rows)
        JRNZ  lx
lx9:    RET
line_y: ; 縦に長い線: 点の数 = |dy| + 1（外へ出たら止まる）
        MV    A,(BP+ldx)
        MV    [ly_sub+2],A      ; err -= |dx|
        MV    A,(BP+ldy)
        MV    [ly_add+2],A      ; err += |dy|
        RC
        SHR   A
        MV    (BP+err),A
        MV    A,(BP+ldy)
        INC   A
        JRNZ  line8
        DEC   A
line8:  MV    (BP+cnt),A
ly:     MV    A,[X]
        OR    A,(BP+msk)
        MV    [X],A
        DEC   (BP+cnt)
        JRZ   ly9
ly_ys:  ROL   (BP+msk)
        JRNC  ly_nx
ly_rs:  ADD   X,I
        DEC   (BP+rows)
        JRZ   ly9
ly_nx:
ly_sub: SUB   (BP+err),0
        JRNC  ly
ly_add: ADD   (BP+err),0
ly_xs:  INC   X
        DEC   (BP+xl)
        JRNZ  ly
ly9:    RET

; 線のループの命令を、向き A（ビット 0 = 左へ、ビット 1 = 上へ）に合わせて書き換える
line_patch:
        MV    (BP+lcur),A
        MV    A,OP_INCX         ; 右へ
        MV    [ly_xs],A
        MV    A,$04
        MV    [lx_rd+1],A
        MV    A,$24
        MV    [lx_wr+1],A
        TEST  (BP+lfl),1
        JRZ   line_patch1
        MV    A,OP_DECX         ; 左へ
        MV    [ly_xs],A
        MV    A,$34
        MV    [lx_rd+1],A
        MV    A,$04
        MV    [lx_wr+1],A
line_patch1:
        MV    A,OP_ROL          ; 下へ
        MV    (BP+tq),OP_ADDXI
        TEST  (BP+lfl),2
        JRZ   line_patch2
        MV    A,OP_ROR          ; 上へ
        MV    (BP+tq),OP_SUBXI
line_patch2:
        MV    [lx_ys],A
        MV    [ly_ys],A
        MV    A,(BP+tq)
        MV    [lx_rs],A
        MV    [ly_rs],A
        RET

; ---- かけ算 ----
; mul8: BA = (ma) × (mb)（符号なし 8 ビット）。qs[a + b] - qs[|a - b|]。X、I が変わる
mul8:   MV    A,(BP+ma)
        ADD   A,(BP+mb)
        MV    (BP+mt),A
        MV    A,0
        ADC   A,0
        MV    (BP+mt+1),A
        MV    BA,(BP+mt)
        ADD   BA,BA
        MV    X,qs_tab
        ADD   X,BA
        MV    I,[X]
        MV    A,(BP+ma)
        SUB   A,(BP+mb)
        JRNC  mul8a
        XOR   A,$FF
        INC   A
mul8a:  MV    (BP+mt),A
        MV    (BP+mt+1),0
        MV    BA,(BP+mt)
        ADD   BA,BA
        MV    X,qs_tab
        ADD   X,BA
        MV    BA,[X]
        SUB   I,BA
        MV    BA,I
        RET

; muls: BA = BA（符号付き）× (mb) ÷ 256（符号付き。絶対値を切り捨て）。かけ算は 1 回だけ
muls:   MV    (BP+mv),BA
        MV    (BP+msgn),0
        TEST  (BP+mv+1),$80
        JRZ   muls1
        MV    I,BA
        MV    BA,0
        SUB   BA,I
        MV    (BP+mv),BA
        MV    (BP+msgn),1
muls1:  MV    (BP+mr),0         ; 256 以上なら、収まるまで半分にして数える（その分だけ後で 2 倍。
muls1a: MV    A,(BP+mv+1)       ; 誤差は 2 の回数乗ドットまでで、そうなるのは画面の外に近い所だけ）
        CMP   A,0
        JRZ   muls2
        RC
        SHR   (BP+mv+1)
        SHR   (BP+mv)
        INC   (BP+mr)
        JR    muls1a
muls2:  MV    A,(BP+mv)         ; 下位 × b の上位バイト
        MV    (BP+ma),A
        CALL  mul8
        EX    A,B
        MV    (BP+mt),A
        MV    (BP+mt+1),0
        MV    BA,(BP+mt)
        CMP   (BP+mr),0
        JRZ   muls3
muls2a: ADD   BA,BA
        DEC   (BP+mr)
        JRNZ  muls2a
muls3:  CMP   (BP+msgn),0
        JRZ   muls4
        MV    I,BA
        MV    BA,0
        SUB   BA,I
muls4:  RET

; mulc: BA = A（符号付き 8 ビット）× (mb) ÷ 64（符号付き）
mulc:   MV    (BP+msgn),0
        TEST  A,$80
        JRZ   mulc1
        XOR   A,$FF
        INC   A
        MV    (BP+msgn),1
mulc1:  MV    (BP+ma),A
        CALL  mul8              ; 127 × 255 まで
        ADD   BA,BA             ; ÷ 64 = × 4 ÷ 256（× 4 してもあふれない大きさに使う）
        ADD   BA,BA
        EX    A,B
        MV    (BP+mt),A
        MV    (BP+mt+1),0
        MV    BA,(BP+mt)
        JR    muls3
