; objects.inc: 行き止まり、出口、物（リング、アイテム、板）、紙飛行機を描く
; （kamihikou.asm から INCLUDE する）

; X のスライスの、中心 ± (vt0)、± (vt1) の四角を (rx0)〜(ry1) に
srect:  MV    A,(BP+vt0)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,[X+SL_SX]
        SUB   BA,I
        MV    (BP+rx0),BA
        MV    BA,[X+SL_SX]
        ADD   BA,I
        MV    (BP+rx1),BA
        MV    A,(BP+vt1)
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

; 実線にする
solid:  MV    (BP+hdot),0
        MV    (BP+vpat),$FF
        RET

; (rx0,ry0)〜(rx1,ry1) の四角に × を描く
cross:  MV    BA,(BP+rx0)
        MV    (BP+ax),BA
        MV    BA,(BP+ry0)
        MV    (BP+ay),BA
        MV    BA,(BP+rx1)
        MV    (BP+bx),BA
        MV    BA,(BP+ry1)
        MV    (BP+by),BA
        CALL  seg_line
        MV    BA,(BP+rx0)
        MV    (BP+ax),BA
        MV    BA,(BP+ry1)
        MV    (BP+ay),BA
        MV    BA,(BP+rx1)
        MV    (BP+bx),BA
        MV    BA,(BP+ry0)
        MV    (BP+by),BA
        JP    seg_line

; ---- いちばん奥のスライスが行き止まりか出口 ----
draw_end:
        MV    A,[nslice]
        DEC   A
        MV    (BP+vk),A
        CALL  slice_k
        MV    A,[X+SL_F]
        TEST  A,F_WALL
        JRNZ  draw_wall
        TEST  A,F_GOAL
        JRNZ  draw_goal
        RET
; 行き止まり: 四角に ×
draw_wall:
        CALL  slice_rect
        CALL  solid
        CALL  rect
        JP    cross
; 出口: 出口の枠と、そのまわりに点滅する点線の枠（光っている）。行き止まり（四角に ×）と違う形にする
draw_goal:
        CALL  solid
        MV    A,[X+SL_HX]
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        MV    (BP+vt1),A
        CALL  srect
        CALL  rect
        MV    A,[count]
        TEST  A,2
        JRZ   draw_goal9
        MV    X,(BP+vp)         ; 光: 3 ドット（上下は 2 ドット）外に点線の枠
        MV    A,[X+SL_HX]
        ADD   A,3
        JRNC  draw_goal1
        MV    A,$FF
draw_goal1:
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        ADD   A,2
        JRNC  draw_goal2
        MV    A,$FF
draw_goal2:
        MV    (BP+vt1),A
        CALL  srect
        MV    (BP+hdot),1
        MV    (BP+vpat),$55
        CALL  rect
        JP    solid             ; 後の物は実線で描く
draw_goal9:
        RET

; ---- 壁がいちばん手前のスライスより手前（ぶつかる直前）。出口なら、抜けた先の空（何も描かない） ----
draw_near_end:
        MV    A,[near_end]
        TEST  A,F_WALL
        JRZ   draw_near_end1
        CALL  solid
        MV    BA,$10000-CX+VL   ; 画面いっぱいの四角
        MV    (BP+rx0),BA
        MV    BA,VR-CX
        MV    (BP+rx1),BA
        MV    BA,$10000-CY
        MV    (BP+ry0),BA
        MV    BA,31-CY
        MV    (BP+ry1),BA
        CALL  rect
        JP    cross
draw_near_end1:
        RET

; ---- 物: 奥から手前へ ----
draw_objs:
        MV    A,[nslice]
        MV    (BP+vk),A
draw_objs1:
        DEC   (BP+vk)
        CALL  slice_k
        MV    A,[X+SL_F]
        TEST  A,F_OBJ
        JRZ   draw_objs8
        CALL  tick_poll
        MV    Y,[X+SL_OBJ]
        MV    A,[Y+2]
        MV    (BP+vox),A
        MV    A,[Y+3]
        MV    (BP+voy),A
        MV    A,[Y+1]
        AND   A,$3F             ; 難易度の印を除く
        MV    (BP+vot),A
        CMP   A,1
        JRZ   draw_objs1a
        CMP   A,6
        JRNZ  draw_objs2
draw_objs1a:
        CALL  draw_ring
        JR    draw_objs8
draw_objs2:
        CMP   A,8
        JRNC  draw_objs3
        CALL  draw_item
        JR    draw_objs8
draw_objs3:
        CALL  draw_block
draw_objs8:
        CMP   (BP+vk),0
        JRNZ  draw_objs1
        RET

; リング: (x, y) を中心に 2 重の枠（輪）。外の枠は 幅 × 3/8、内の枠は 幅 × 1/4（高さも同じ割合）。
; 裏ルートのリングは点線
draw_ring:
        CALL  obj_center        ; (vix, viy) = 輪の中心
        CALL  solid
        CMP   (BP+vot),6
        JRNZ  draw_ring1
        MV    (BP+hdot),1
        MV    (BP+vpat),$55
draw_ring1:
        MV    X,(BP+vp)
        MV    A,[X+SL_HX]       ; 外: 幅 ÷ 4 + 幅 ÷ 8 + 1
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+vt0),A
        RC
        SHR   A
        ADD   A,(BP+vt0)
        INC   A
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+vt1),A
        RC
        SHR   A
        ADD   A,(BP+vt1)
        INC   A
        MV    (BP+vt1),A
        CALL  ring_rect
        MV    X,(BP+vp)         ; 内: 幅 ÷ 4、高さ ÷ 4
        MV    A,[X+SL_HX]
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        RC
        SHR   A
        RC
        SHR   A
        MV    (BP+vt1),A
        CMP   (BP+vt0),2        ; 遠くて小さいときは内の枠を描かない
        JRC   draw_ring9
; (vix, viy) を中心に、± (vt0)、± (vt1) の四角
ring_rect:
        MV    A,(BP+vt0)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+vix)
        SUB   BA,I
        MV    (BP+rx0),BA
        MV    BA,(BP+vix)
        ADD   BA,I
        MV    (BP+rx1),BA
        MV    A,(BP+vt1)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+viy)
        SUB   BA,I
        MV    (BP+ry0),BA
        MV    BA,(BP+viy)
        ADD   BA,I
        MV    (BP+ry1),BA
        JP    rect
draw_ring9:
        RET

; 物の中心の相対の座標 (vix, viy) = スライスの中心 + (x × 2, y × 2) × 幅、高さ ÷ 256（X = (vp) のスライス）
obj_center:
        MV    X,(BP+vp)
        MV    A,[X+SL_HX]
        MV    (BP+mb),A
        MV    A,(BP+vox)
        CALL  sext
        ADD   BA,BA
        CALL  muls
        MV    X,(BP+vp)
        MV    I,[X+SL_SX]
        ADD   BA,I
        MV    (BP+vix),BA
        MV    A,[X+SL_HY]
        MV    (BP+mb),A
        MV    A,(BP+voy)
        CALL  sext
        ADD   BA,BA
        CALL  muls
        MV    X,(BP+vp)
        MV    I,[X+SL_SY]
        ADD   BA,I
        MV    (BP+viy),BA
        RET

; アイテム: (x, y) に小さい箱。近ければ中に印
draw_item:
        CALL  solid
        CALL  obj_center
        MV    X,(BP+vp)
        MV    A,[X+SL_HX]       ; 大きさ: 幅 ÷ 8 + 1、高さ ÷ 4 + 1
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt1),A
        MV    A,(BP+vt0)        ; 四角
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+vix)
        SUB   BA,I
        MV    (BP+rx0),BA
        MV    BA,(BP+vix)
        ADD   BA,I
        MV    (BP+rx1),BA
        MV    A,(BP+vt1)
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,(BP+viy)
        SUB   BA,I
        MV    (BP+ry0),BA
        MV    BA,(BP+viy)
        ADD   BA,I
        MV    (BP+ry1),BA
        CALL  rect
        CMP   (BP+vt0),5        ; 近いときだけ印（5 × 5）
        JRC   draw_item9
        MV    BA,(BP+vix)
        MV    I,2
        SUB   BA,I
        CALL  rel_x
        JRC   draw_item9
        CMP   A,VR-4
        JRNC  draw_item9
        MV    (BP+vt0),A        ; 左の x
        MV    BA,(BP+viy)
        MV    I,2
        SUB   BA,I
        CALL  rel_y
        JRC   draw_item9
        CMP   A,27
        JRNC  draw_item9
        MV    (BP+vt1),A        ; 上の y
        MV    A,(BP+vot)        ; 印 = item_pics + (種類 - 2) × 5
        SUB   A,2
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,A
        ADD   A,(BP+tq)
        MV    X,item_pics
        ADD   X,A
        MV    (BP+vip),X
        MV    (BP+cnt2),5
draw_item1:
        MV    X,(BP+vip)
        MV    A,[X++]
        MV    (BP+vip),X
        MV    (BP+vt2),A
        MV    A,(BP+vt1)
        MV    (BP+qy),A
        MV    A,(BP+vt0)
        MV    (BP+qx),A
draw_item2:
        RC
        SHR   (BP+vt2)
        JRNC  draw_item3
        CALL  pset
draw_item3:
        INC   (BP+qy)
        CMP   (BP+vt2),0
        JRNZ  draw_item2
        INC   (BP+vt0)
        DEC   (BP+cnt2)
        JRNZ  draw_item1
draw_item9:
        RET

; 板: ふさぐ所の四角を、枠と網かけで描く
draw_block:
        CALL  solid
        CALL  slice_rect        ; まず全体
        MV    A,(BP+vot)
        CMP   A,8               ; top: 下の辺を中心へ
        JRNZ  draw_block1
        MV    BA,[X+SL_SY]
        MV    (BP+ry1),BA
        JR    draw_block8
draw_block1:
        CMP   A,9               ; bottom
        JRNZ  draw_block2
        MV    BA,[X+SL_SY]
        MV    (BP+ry0),BA
        JR    draw_block8
draw_block2:
        CMP   A,10              ; left
        JRNZ  draw_block3
        MV    BA,[X+SL_SX]
        MV    (BP+rx1),BA
        JR    draw_block8
draw_block3:
        CMP   A,11              ; right
        JRNZ  draw_block4
        MV    BA,[X+SL_SX]
        MV    (BP+rx0),BA
        JR    draw_block8
draw_block4:
        CMP   A,12              ; hbar: 高さ ÷ 4
        JRNZ  draw_block5
        MV    A,[X+SL_HY]
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt1),A
        MV    A,[X+SL_HX]
        MV    (BP+vt0),A
        CALL  srect
        JR    draw_block8
draw_block5:                    ; vbar: 幅 ÷ 4
        MV    A,[X+SL_HX]
        RC
        SHR   A
        RC
        SHR   A
        INC   A
        MV    (BP+vt0),A
        MV    A,[X+SL_HY]
        MV    (BP+vt1),A
        CALL  srect
draw_block8:
        CALL  rect
        JP    fill_half         ; 中を網かけ（市松模様）にして、灰色の板に見せる

; ---- 紙飛行機（画面の真ん中、いちばん下の 3 行目。後ろの少し上から見ている） ----
PLANE_X EQU   CX-PW/2
draw_plane:
        MV    A,[plane_fr]
        MV    X,screen+720+PLANE_X
; 紙飛行機の形 A を X の所（1 バイト行）に描く
put_plane:
        MV    Y,plane_spr
        CMP   A,0
        JRZ   draw_plane2
        MV    (BP+cnt2),A
draw_plane1:
        MV    A,PW*2
        ADD   Y,A
        DEC   (BP+cnt2)
        JRNZ  draw_plane1
draw_plane2:
        MV    (BP+cnt2),PW
draw_plane3:
        MV    A,[Y+PW]
        MV    (BP+tq+1),A
        MV    A,[Y++]
        MV    (BP+tq),A
        MV    A,[X]
        AND   A,(BP+tq)
        OR    A,(BP+tq+1)
        MV    [X++],A
        DEC   (BP+cnt2)
        JRNZ  draw_plane3
        RET

; 横風の区間: トンネルの所に、風下へ流れる短い筋を 3 本描く（1 コマに 3 × nt ドット流れる）
XW_LEN  EQU   10                ; 筋の長さ
draw_xwind:
        MV    A,[fstate]        ; 出口を抜けた: 空を流れる風の筋
        CMP   A,FS_GOAL
        JRNZ  draw_xwind0
        MV    A,$48
        JR    draw_xwind0a
draw_xwind0:
        MV    X,[cur_seg]
        MV    A,[X+3]
        TEST  A,$08
        JRZ   draw_xwind9
draw_xwind0a:
        MV    (BP+tq),A
        MV    A,[nt]            ; 流れる量 = nt × 3（左へ吹くときは引く）
        MV    (BP+tq+1),A
        ADD   A,A
        ADD   A,(BP+tq+1)
        TEST  (BP+tq),$40
        JRZ   draw_xwind1
        XOR   A,$FF
        INC   A
draw_xwind1:
        MV    (BP+tq+1),A
        MV    A,[xw_pos]
        ADD   A,(BP+tq+1)
        MV    [xw_pos],A
        MV    (BP+vt0),A
        MV    (BP+hdot),0
        MV    X,xw_tab
        MV    (BP+cnt2),3
draw_xwind2:
        MV    A,[X++]           ; y
        MV    (BP+qy),A
        MV    A,[X++]           ; ずらし
        ADD   A,(BP+vt0)
        AND   A,127
        ADD   A,VL+2
        MV    (BP+qx),A
        ADD   A,XW_LEN-1
        MV    (BP+qx2),A
        PUSHS X
        CALL  hline
        POPS  X
        DEC   (BP+cnt2)
        JRNZ  draw_xwind2
draw_xwind9:
        RET
xw_tab: DB    10,0, 16,85, 22,40  ; 筋の y とずらし

; ---- 障害物に当たった: トンネルの所を白黒反転して点滅させ、右と下へずらして揺らす（FX_FRAMES コマ） ----
; fx_tab は後ろのコマから: 横のずれ（ドット）、印（ビット 0 白黒反転、ビット 1 下へ 1 ドット）。
; 毎コマ描き直すので、ずらすコマとずらさないコマが交互に来ると揺れに見える
FX_FRAMES EQU 8
fx_tab: DB    0,0, 1,0, 0,0, 2,1, 0,2, 3,1, 0,0, 4,3
hit_fx: MV    A,[fx_n]
        CMP   A,0
        JRZ   hit_fx9
        DEC   A
        MV    [fx_n],A
        ADD   A,A
        MV    X,fx_tab
        ADD   X,A
        MV    A,[X+1]
        MV    (BP+vt2),A
        MV    A,[X]
        MV    (BP+vt0),A
        CMP   A,0
        JRZ   hit_fx3
        MV    Y,screen+VR+1     ; 右へずらす: 行ごとに、右の端から
        MV    (BP+cnt2),4
hit_fx1:
        MV    X,Y
        MV    A,(BP+vt0)
        SUB   X,A
        MV    A,VW
        SUB   A,(BP+vt0)
        MV    (BP+cnt),A
hit_fx2:
        MV    A,[--X]
        MV    [--Y],A
        DEC   (BP+cnt)
        JRNZ  hit_fx2
        MV    A,(BP+vt0)        ; 空いた左は消す
        MV    (BP+cnt),A
        MV    A,0
hit_fx2a:
        MV    [--Y],A
        DEC   (BP+cnt)
        JRNZ  hit_fx2a
        MV    BA,240+VW         ; 次の行の右の端
        ADD   Y,BA
        DEC   (BP+cnt2)
        JRNZ  hit_fx1
hit_fx3:
        TEST  (BP+vt2),2
        JRZ   hit_fx5
        MV    X,screen+VL       ; 下へ 1 ドット: 縦の 4 バイトを続けて左へシフト（ビット 0 が上）
        MV    Y,screen+480+VL
        MV    (BP+cnt),VW
hit_fx4:
        RC
        MV    A,[X]
        SHL   A
        MV    [X],A
        MV    A,[X+240]
        SHL   A
        MV    [X+240],A
        MV    A,[Y]
        SHL   A
        MV    [Y],A
        MV    A,[Y+240]
        SHL   A
        MV    [Y+240],A
        INC   X
        INC   Y
        DEC   (BP+cnt)
        JRNZ  hit_fx4
hit_fx5:
        TEST  (BP+vt2),1
        JRZ   hit_fx9
        MV    X,screen+VL       ; 白黒反転
        MV    (BP+cnt2),4
hit_fx6:
        MV    (BP+cnt),VW
hit_fx7:
        MV    A,[X]
        XOR   A,$FF
        MV    [X++],A
        DEC   (BP+cnt)
        JRNZ  hit_fx7
        MV    BA,240-VW
        ADD   X,BA
        DEC   (BP+cnt2)
        JRNZ  hit_fx6
hit_fx9:
        RET
