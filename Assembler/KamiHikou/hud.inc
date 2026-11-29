; hud.inc: 字と計器（kamihikou.asm から INCLUDE する）
;
; 字は ROM の字形を使わず、make_data.py で描いた font_s.bin（5 × 7、6 ドットおき）で描く。
; 文字コードは ASCII（20h〜5Fh）。
; (tx) = x（ドット）、(trow) = 行（0〜3）。(tinv) = FFh で白黒を反転。
;
; 計器: 左（x = 0〜30）に案内の矢印（0〜2 行）とパワー（3 行）、右（x = 177〜239）に
; SCORE と得点（0、1 行）、DAMAGE とダメージ（2、3 行）。仕切りの縦線は x = 31 と 176。

; 1 字（小）。A = 文字コード。tx が 6 進む。X と IL は変えない
put_s:  PUSHS X
        PUSHS IL
        SUB   A,$20
        MV    (BP+tval),A
        MV    (BP+tval+1),0
        MV    BA,(BP+tval)      ; × 6
        ADD   BA,BA
        MV    I,BA
        ADD   BA,BA
        ADD   BA,I
        MV    X,font_s
        ADD   X,BA
        CALL  text_addr
        CMP   (BP+tx),235
        JRNC  put_s3
        MV    IL,6
put_s2: MV    A,[X++]
        XOR   A,(BP+tinv)
        MV    [Y++],A
        DEC   IL
        JRNZ  put_s2
put_s3: ADD   (BP+tx),6
        POPS  IL
        POPS  X
        RET

; Y = screen + trow × 240 + tx
text_addr:
        MV    A,(BP+trow)
        ADD   A,A
        ADD   A,A
        ADD   A,A               ; × 64 = ytab の 1 行分（8 バイト × 8）
        ADD   A,A
        ADD   A,A
        ADD   A,A
        MV    Y,ytab
        ADD   Y,A
        MV    Y,[Y]
        MV    A,(BP+tx)
        ADD   Y,A
        RET

; 文字列（0 で終わる）。X = 文字列
str_s:  MV    A,[X++]
        CMP   A,0
        JRZ   str_end
        CALL  put_s
        JR    str_s
str_end:
        RET

; 画面の真ん中にそろえる。X = 文字列、(trow) = 行
center_s:
        MV    (BP+tch),120
center_s0:                      ; (tch) = 真ん中の x
        CALL  str_len
        MV    (BP+mtmp),A       ; tx = 真ん中 - 3 × 字数
        ADD   A,A
        ADD   A,(BP+mtmp)
        MV    (BP+mtmp),A
        MV    A,(BP+tch)
        SUB   A,(BP+mtmp)
        JRNC  center_s1
        MV    A,0
center_s1:
        MV    (BP+tx),A
        JR    str_s
; 見出し: X = 文字列、(trow) = 行。真ん中にそろえ、左右に細い線（静かな画面の飾り）
deco_s: MV    A,(BP+trow)       ; 線の y = 行 × 8 + 3
        ADD   A,A
        ADD   A,A
        ADD   A,A
        ADD   A,3
        MV    (BP+lcnt),A
        CALL  center_s          ; tx は終わりの x
        MV    (BP+hdot),0
        MV    A,(BP+lcnt)
        MV    (BP+qy),A
        MV    A,(BP+tx)         ; 右の線: 終わり + 4 から 18 ドット
        ADD   A,4
        MV    (BP+qx),A
        ADD   A,17
        MV    (BP+qx2),A
        CALL  hline
        MV    A,(BP+mtmp)       ; 左の線: 始め（120 - 3 × 字数）- 22 から 18 ドット
        MV    (BP+tq),A
        MV    A,120
        SUB   A,(BP+tq)
        SUB   A,22
        MV    (BP+qx),A
        ADD   A,17
        MV    (BP+qx2),A
        CALL  hline
        MV    A,(BP+lcnt)       ; 細い点線で、線の先を消えるように
        MV    (BP+qy),A
        RET

; トンネルの所の真ん中にそろえる（小さい字）
center_v:
        MV    (BP+tch),CX
        JR    center_s0

; A = X の文字列の字数（X は変えない）
str_len:
        PUSHS X
        MV    (BP+mtmp),0
str_len1:
        MV    A,[X++]
        CMP   A,0
        JRZ   str_len2
        INC   (BP+mtmp)
        JR    str_len1
str_len2:
        MV    A,(BP+mtmp)
        POPS  X
        RET

; 得点（BCD 5 バイト）を 10 桁の字にして nbuf に入れる。X = nbuf
score_str:
        MV    Y,score
score_str_y:
        MV    X,nbuf
        MV    IL,5
score_str1:
        MV    A,[Y++]
        MV    (BP+tch),A
        SWAP  A
        AND   A,$0F
        ADD   A,'0'
        MV    [X++],A
        MV    A,(BP+tch)
        AND   A,$0F
        ADD   A,'0'
        MV    [X++],A
        DEC   IL
        JRNZ  score_str1
        MV    A,0
        MV    [X],A
        MV    X,nbuf
        RET

; 仮想画面を消す
clear_screen:
        MV    Y,screen
        MV    (BP+cnt),30
clear_screen1:
        MV    I,32
        MVL   [Y++],(ZERO)
        DEC   (BP+cnt)
        JRNZ  clear_screen1
        RET

; 札を描く: X = 札（桁数、続けて 1 桁 1 バイト）、Y = 描く所
put_badge:
        MV    A,[X++]
        MV    (BP+tch),A
put_badge1:
        MV    A,[X++]
        MV    [Y++],A
        DEC   (BP+tch)
        JRNZ  put_badge1
        RET

; ---- 飛ぶ画面の枠: 仕切り、札 ----
make_back:
        CALL  clear_screen
        MV    X,screen+VL-1     ; 仕切りの縦線
        MV    Y,screen+VR+1
        MV    (BP+cnt),4
make_back1:
        MV    A,$FF
        MV    [X],A
        MV    [Y],A
        MV    BA,240
        ADD   X,BA
        ADD   Y,BA
        DEC   (BP+cnt)
        JRNZ  make_back1
        MV    X,screen+ALT_X    ; 高度のバーの枠（左右の縦線）
        MV    (BP+cnt),4
make_back2:
        MV    A,$FF
        MV    [X],A
        MV    [X+4],A
        MV    BA,240
        ADD   X,BA
        DEC   (BP+cnt)
        JRNZ  make_back2
        MV    X,b_score
        MV    Y,screen+RP_X
        CALL  put_badge
        MV    X,b_damage
        MV    Y,screen+480+RP_X
        CALL  put_badge
        CALL  stage_marks       ; 右上: いまのステージの番号（黒地に白抜き）
        MV    (BP+pdirty),$FF
        RET

RP_X    EQU   188               ; 右の計器の左端
AR_X    EQU   1                 ; 案内の矢印の左端（32 × 32）
ALT_X   EQU   35                ; 高度のバーの左端（枠を入れて 5 桁）

; ---- 計器: 変わった所だけ描いて、pdirty にその行のビットを立てる ----
draw_hud:
        CALL  hud_arrow
        CALL  hud_alt
        CALL  hud_score
        JP    hud_damage

; 案内の矢印（0〜3 行、x = 1〜32）。近づくと点滅
hud_arrow:
        MV    A,[arrow]
        CMP   A,0
        JRZ   hud_arrow1
        MV    BA,[arrow_d]      ; 768 より近ければ点滅
        MV    I,768
        SUB   BA,I
        JRNC  hud_arrow1a
        MV    A,[count]
        TEST  A,2
        MV    A,0
        JRNZ  hud_arrow1
hud_arrow1a:
        MV    A,[arrow]
hud_arrow1:
        MV    (BP+tq),A
        MV    A,[hud_last]
        CMP   (BP+tq),A
        JRZ   hud_arrow9
        MV    A,(BP+tq)
        MV    [hud_last],A
        OR    (BP+pdirty),$0F
        MV    Y,screen+AR_X      ; 消す
        CALL  clr32
        MV    Y,screen+240+AR_X
        CALL  clr32
        MV    Y,screen+480+AR_X
        CALL  clr32
        MV    Y,screen+720+AR_X
        CALL  clr32
        MV    A,(BP+tq)
        CMP   A,0
        JRZ   hud_arrow9
        DEC   A                 ; arrow_pics + (矢印 - 1) × 128
        MV    X,arrow_pics
        JRZ   hud_arrow3
        MV    (BP+tq),A
hud_arrow2:
        MV    A,128
        ADD   X,A
        DEC   (BP+tq)
        JRNZ  hud_arrow2
hud_arrow3:
        MV    Y,screen+AR_X
        CALL  cpy32
        MV    Y,screen+240+AR_X
        CALL  cpy32
        MV    Y,screen+480+AR_X
        CALL  cpy32
        MV    Y,screen+720+AR_X
        CALL  cpy32
hud_arrow9:
        RET
clr32:  MV    I,32
        MVL   [Y++],(ZERO)
        RET
cpy32:  MV    I,32
        MVL   (BP+TBUF),[X++]
        MV    I,32
        MVL   [Y++],(BP+TBUF)
        RET

; 高度のバー（x = ALT_X〜ALT_X + 4、0〜3 行）。枠の中（x + 1〜x + 3）を、下から、いまの高さまで塗る。
; 高さ h = (LIMY - ply) ÷ 2 × 38 ÷ 256（天井 29、床 0）
hud_alt:
        MV    BA,[ply]
        MV    I,BA
        MV    BA,LIMY
        SUB   BA,I
        MV    (BP+ma),BA
        RC
        SHR   (BP+ma+1)
        SHR   (BP+ma)
        MV    (BP+mb),38
        CALL  mul8
        EX    A,B               ; A = h
        MV    (BP+tq),A
        MV    A,[hud_last+1]
        CMP   (BP+tq),A
        JRZ   bar9
        MV    A,(BP+tq)
        MV    [hud_last+1],A
        OR    (BP+pdirty),$0F
        MV    A,31              ; 塗る所の上の y = 31 - h
        SUB   A,(BP+tq)
        MV    (BP+tq+1),A
        MV    Y,screen+ALT_X+1
        MV    (BP+vt0),0        ; 行 × 8
hud_alt1:
        MV    A,(BP+tq+1)
        SUB   A,(BP+vt0)
        JRC   hud_alt2          ; この行は全部塗る
        CMP   A,8
        JRNC  hud_alt3          ; この行は塗らない
        MV    X,top_mask
        ADD   X,A
        MV    A,[X]
        JR    hud_alt4
hud_alt2:
        MV    A,$FF
        JR    hud_alt4
hud_alt3:
        MV    A,0
hud_alt4:
        CMP   (BP+vt0),0        ; 枠の上の辺と下の辺
        JRNZ  hud_alt5
        OR    A,$01
hud_alt5:
        CMP   (BP+vt0),24
        JRNZ  hud_alt6
        OR    A,$80
hud_alt6:
        MV    [Y++],A
        MV    [Y++],A
        MV    [Y++],A
        MV    A,237
        ADD   Y,A
        ADD   (BP+vt0),8
        CMP   (BP+vt0),32
        JRNZ  hud_alt1
        RET

; ダメージのバー（3 行、x = 188〜238）。1 ドット = 5
hud_damage:
        MV    A,[dmg_dirty]
        CMP   A,0
        JRZ   hud_damage9
        MV    A,0
        MV    [dmg_dirty],A
        OR    (BP+pdirty),$80
        MV    A,[damage]        ; 1 ドット = 5（48 まで）
        MV    (BP+tq+1),0
hud_damage1:
        SUB   A,5
        JRC   hud_damage2
        INC   (BP+tq+1)
        JR    hud_damage1
hud_damage2:
        MV    Y,screen+720+RP_X
        MV    (BP+cnt2),51
        MV    (BP+tq),$7E
        MV    (BP+err),0        ; 区切りなし（ただの黒い塗り）
        JP    bar
hud_damage9:
        RET

; バー: Y = 左端、(cnt2) = 幅、(tq+1) = 満たす長さ、(tq) = 満たす形、(err) = 1 なら区切り
; （2 ドット塗って 1 ドットあける、LED のような形）
bar:    MV    A,$7E             ; 左の端
        MV    [Y++],A
        DEC   (BP+cnt2)
        DEC   (BP+cnt2)
        MV    (BP+cnt),0
bar1:   MV    A,$42
        CMP   (BP+tq+1),0
        JRZ   bar2
        DEC   (BP+tq+1)
        CMP   (BP+err),0        ; 区切りなし
        JRZ   bar1a
        CMP   (BP+cnt),2
        JRZ   bar2
bar1a:
        MV    A,(BP+tq)
bar2:   MV    [Y++],A
        INC   (BP+cnt)
        CMP   (BP+cnt),3
        JRNZ  bar3
        MV    (BP+cnt),0
bar3:   DEC   (BP+cnt2)
        JRNZ  bar1
        MV    A,$7E             ; 右の端
        MV    [Y],A
bar9:   RET

; 得点（1 行、x = 194〜238、5 ドットおき）。7 セグメントの数字、9 桁（上の桁も 0 で出す）
hud_score:
        MV    A,[score_dirty]
        CMP   A,0
        JRZ   hud_score9
        MV    A,0
        MV    [score_dirty],A
        OR    (BP+pdirty),$20
        CALL  score_str         ; nbuf に 10 桁。下の 8 桁を出す
        INC   X
        INC   X
        MV    Y,screen+240+VR+5 ; x = 190〜236（6 ドットおき。字の右の空きは書かない）
        MV    (BP+cnt),8
hud_score1:
        MV    A,[X++]
        SUB   A,'0'
hud_score3:
        PUSHS X
        CALL  put_digit
        POPS  X
        DEC   (BP+cnt)
        JRNZ  hud_score1
hud_score9:
        RET

; 得点の字（小さい字。ゲームオーバーの画面と同じ）を 1 字: A = 0〜9。Y に 5 桁書き、Y は 6 進む
put_digit:
        ADD   A,'0'-$20         ; X = font_s + (A + '0' - 20h) × 6
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,(BP+tq)
        ADD   A,A
        MV    X,font_s
        ADD   X,A
        MV    I,5
        MVL   (BP+TBUF),[X++]
        MV    I,5
        MVL   [Y++],(BP+TBUF)
        INC   Y
        RET

; 右上（0 行、x = 230〜237）に、いまのステージの番号（小さい字）を 8 × 8 の黒地に白抜きで
stage_marks:
        MV    Y,screen+230
        MV    A,$FF             ; 左の縁（2 ドット）
        MV    [Y++],A
        MV    [Y++],A
        MV    A,[stage]         ; 小さい字の '1'〜'4'（font_s の 4 桁）
        ADD   A,'1'-$20
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,(BP+tq)
        ADD   A,A
        MV    X,font_s
        ADD   X,A
        MV    (BP+cnt),4
stage_marks1:
        MV    A,[X++]
        XOR   A,$FF
        MV    [Y++],A
        DEC   (BP+cnt)
        JRNZ  stage_marks1
        MV    A,$FF             ; 右の縁（2 ドット）
        MV    [Y++],A
        MV    [Y],A
        RET

; ---- 知らせ（トンネルの所の 0 行目に小さい字。白黒を反転して目立たせる） ----
; 新しい知らせは 1 回だけ字を描いて、その所を msg_img に取っておく。次のコマからは写すだけ
show_msg:
        MV    A,[msg]
        CMP   A,0
        JRZ   show_msg9
        DEC   A
        MV    [msg],A
        MV    A,[msg_new]
        CMP   A,0
        JRZ   show_msg2
        MV    A,0
        MV    [msg_new],A
        MV    X,[msg_ptr]
        MV    (BP+trow),0
        MV    (BP+tinv),$FF
        CALL  center_v
        MV    (BP+tinv),0
        MV    X,[msg_ptr]       ; 幅 = 6 × 字数 + 1、左の x = 終わりの x - 幅
        CALL  str_len           ; （字の右には黒い空きがあるが、左にはないので、左に黒い列を 1 本足す）
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,(BP+tq)
        ADD   A,A
        INC   A
        MV    [msg_w],A
        MV    (BP+tq),A
        MV    A,(BP+tx)
        SUB   A,(BP+tq)
        MV    [msg_x],A
        MV    X,screen          ; 画面 → msg_img
        ADD   X,A
        MV    A,$FF             ; 左の黒い列
        MV    [X],A
        MV    Y,msg_img
        JR    copy_msg
show_msg2:                      ; msg_img → 画面
        MV    A,[msg_x]
        MV    Y,screen
        ADD   Y,A
        MV    X,msg_img
copy_msg:
        MV    A,[msg_w]
        MV    (BP+cnt2),A
; X から Y へ (cnt2) バイト（28 バイトずつ内部 RAM を通す）
copy_n: MV    A,(BP+cnt2)
        CMP   A,29
        JRC   copy_n1
        MV    A,28
copy_n1:
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        SUB   (BP+cnt2),A
        MV    I,(BP+tq)
        MVL   (BP+TBUF),[X++]
        MV    I,(BP+tq)
        MVL   [Y++],(BP+TBUF)
        CMP   (BP+cnt2),0
        JRNZ  copy_n
show_msg9:
        RET
