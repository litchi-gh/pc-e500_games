; fly.inc: 飛ぶ処理。キー、動き、壁、分かれ道、物、得点（kamihikou.asm から INCLUDE する）
;
; 自分の位置 plx、ply はトンネルの中心からのずれ（壁が ±256。x は + が右、y は + が下）。
; 1 コマの処理は、前のコマにかかったタイマの回数 nt だけ繰り返す（速さは 16 ミリ秒あたり）。

ACCX    EQU   2                 ; 4 6 で左右に速くなる量（少しずつ速くなるので、早めに切る）
VXM     EQU   14                ; 左右の速さの上限
FRX     EQU   1                 ; キーを離したとき左右の速さが減る量
BOUNCE  EQU   6                 ; 壁に当たったとき跳ね返る速さ
AU      EQU   2                 ; SPACE で上へ速くなる量（重力の分を引く前）
GRAV    EQU   1                 ; 重力
VUM     EQU   8                 ; 上る速さの上限
VDM     EQU   3                 ; 滑空で下る速さの上限
LIMX    EQU   212               ; 壁に当たる横の位置
LIMY    EQU   200               ; 天井、床に当たる縦の位置
PLW     EQU   36                ; 板に当たる紙飛行機の幅の半分
PLH     EQU   28                ; 高さの半分
DMAX    EQU   240               ; ダメージの最大（これで墜落）
D_WALL  EQU   1                 ; 壁に続けてこすれている間、タイマ 1 回ごとのダメージ
WALL_GRACE EQU 31               ; 壁にこすれ始めてから、ダメージになるまで（タイマの回数、約 0.5 秒）
WALL_GAP EQU  20                ; これだけ離れていたら、こすれるのは終わり（約 0.3 秒。跳ね返って離れる間は続き）
D_BLOCK EQU   20                ; 板（と分かれ目の柱）に当たったダメージ
HEALN   EQU   16                ; ダメージが 1 戻るまでのタイマの回数（約 0.26 秒）
HEALW   EQU   124               ; ダメージを受けてから戻り始めるまでのタイマの回数（約 2 秒）
HEALMIN EQU   DMAX/4            ; ダメージはここ（ゲージの 1/4）までしか戻らない
RING_R  EQU   96                ; リングの内側（中心から縦横ともこれより近ければ通った）
RING_HEAL EQU 20                ; リングで戻るダメージ
PILW    EQU   40                ; 左右の分かれ目の柱に当たる横の近さ
PILH    EQU   32                ; 上下の分かれ目の柱に当たる縦の近さ
XWIND   EQU   2                 ; 横風で流される量（タイマ 1 回ごと）
WINDLEN  EQU   250               ; 追い風の長さ（タイマの回数、約 4 秒）
MAPLEN   EQU   1240              ; 地図の効き目（タイマの回数、約 20 秒）
OBST_D  EQU   1024              ; 横に広がる板がこれより近くなると、よける向きの案内を出す
ARR_DIST EQU   2304              ; 分かれ道がこれより近くなると矢印を出す（地図のときは倍）

; 飛ぶ状態（fstate）
FS_FLY  EQU   0
FS_GOAL EQU   1                 ; 出口に着いた
FS_DEAD EQU   2                 ; 行き止まりにぶつかった
FS_CRASH EQU  3                 ; ダメージがいっぱいで墜落

; ---- ステージを始める ----
fly_init:
        MV    A,0
        MV    X,fly_vars
        MV    I,fly_vars_end-fly_vars
fly_init1:
        MV    [X++],A
        DEC   I
        JRNZ  fly_init1
        MV    A,WALL_GAP        ; 壁: こすれていない
        MV    [wl_gap],A
        MV    BA,HOLD_H0        ; 上昇の音の高さ（押し始めの音を出す前に押していても、低い音から）
        MV    [hold_h],BA
        MV    A,[level]         ; この難易度で出す板: 種類のバイトが (難易度 + 1) × 64 より小さいもの
        MV    X,lim_tab
        ADD   X,A
        MV    A,[X]
        MV    [obj_lim+1],A
        MV    A,MINTICK
        MV    [nt],A
        MV    (BP+pdirty),$FF
        MV    A,$FF
        MV    [hud_last],A
        MV    [hud_last+1],A
        MV    [hud_last+2],A
        MV    A,1
        MV    [score_dirty],A
        MV    [dmg_dirty],A     ; ダメージのバーも最初に描く
        MV    A,[stage]         ; stage_tab + stage × 10
        ADD   A,A
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,A
        ADD   A,(BP+tq)
        MV    X,stage_tab
        ADD   X,A
        MV    Y,[X]
        MV    [cur_seg],Y
        MV    A,[level]         ; 速さ = ステージの速さ + 難易度 × 2 - 2（EASY - 2、NORMAL ± 0、HARD + 2）
        ADD   A,A
        MV    (BP+tq),A
        MV    A,[X+3]
        ADD   A,(BP+tq)
        SUB   A,2
        MV    [base_spd],A
        MV    Y,[X+4]
        MV    [st_name],Y
        MV    Y,[X+7]
        MV    [st_sub],Y
        MV    X,[cur_seg]
        MV    Y,[X+11]
        MV    [cur_obj],Y
        RET

; ---- 1 コマ分飛ぶ（nt 回） ----
fly:    TEST  (pad_new),PAD_A   ; 上昇の音: 押し始めは低い音を長めに、押している間は少しずつ高く
        JRZ   fly0a
        MV    BA,HOLD_H0
        MV    [hold_h],BA
        MV    BA,HOLD_BUD0
        JR    fly0b
fly0a:  TEST  (pad_now),PAD_A
        JRZ   fly0
        MV    BA,HOLD_BUD
fly0b:  MV    [hold_b],BA
        CALL  snd_hold
fly0:   MV    A,[nt]
        MV    [fly_n],A
        CALL  drift_calc
fly1:   CALL  steer_tick        ; 動きと壁はタイマ 1 回ずつ
        CALL  move_tick
        MV    A,[fly_n]
        DEC   A
        MV    [fly_n],A
        JRNZ  fly1
        CALL  advance           ; 進むのはまとめて（速さ × nt）
        CALL  timers
        JP    plane_pose

; カーブで外へ流される量（タイマ 1 回ごと）= カーブ × 速さ ÷ 32。横風の区間では、さらに風下へ XWIND
drift_calc:
        MV    X,[cur_seg]
        MV    A,[X+1]
        CALL  drift1
        MV    [dfx],BA
        MV    X,[cur_seg]
        CALL  xwind_adj
        MV    X,[cur_seg]
        MV    A,[X+2]
        CALL  drift1
        MV    [dfy],BA
        RET
drift1: MV    (BP+msgn),0
        TEST  A,$80
        JRZ   drift2
        XOR   A,$FF
        INC   A
        MV    (BP+msgn),1
drift2: MV    (BP+ma),A
        MV    A,[speed]
        MV    (BP+mb),A
        CALL  mul8
        MV    (BP+mt),BA        ; ÷ 32 = × 8 ÷ 256
        ADD   BA,BA
        ADD   BA,BA
        ADD   BA,BA
        EX    A,B
        MV    (BP+mt),A
        MV    (BP+mt+1),0
        MV    BA,(BP+mt)
        CMP   (BP+msgn),0
        JRZ   drift3
        MV    I,BA
        MV    BA,0
        SUB   BA,I
drift3: RET

; X の seg が横風の区間なら、dfx を風下へ XWIND ずらす（ビット 3 = 横風、ビット 6 = 1 なら左へ）
xwind_adj:
        MV    A,[X+3]
        TEST  A,$08
        JRZ   xwind_adj9
        MV    (BP+tq),A
        MV    BA,[dfx]
        MV    I,XWIND
        TEST  (BP+tq),$40
        JRNZ  xwind_adj1
        SUB   BA,I              ; 右へ吹く（dfx は引くので、引く量を減らす）
        MV    [dfx],BA
        RET
xwind_adj1:
        ADD   BA,I              ; 左へ吹く
        MV    [dfx],BA
xwind_adj9:
        RET

; ---- キー（タイマ 1 回分） ----
steer_tick:
        MV    BA,[velx]
        TEST  (pad_now),PAD_LEFT
        JRZ   steer1
        MV    I,ACCX
        SUB   BA,I
        JR    steer3
steer1: TEST  (pad_now),PAD_RIGHT
        JRZ   steer2
        MV    I,ACCX
        ADD   BA,I
        JR    steer3
steer2: MV    (BP+tq),BA        ; 離している: 0 へ近づける
        TEST  (BP+tq+1),$80
        JRNZ  steer2a
        MV    I,FRX
        SUB   BA,I
        JRNC  steer3
        MV    BA,0
        JR    steer3
steer2a:
        MV    I,FRX
        ADD   BA,I
        JRNC  steer3
        MV    BA,0
steer3: MV    I,VXM             ; -VXM〜VXM
        CALL  clamp_s
        MV    [velx],BA
        ; 上下: SPACE で上る、離すと滑空で下る
        TEST  (pad_now),PAD_A
        JRZ   steer5
        MV    BA,[vely]
        MV    I,AU
        SUB   BA,I
        MV    I,VUM
        CALL  clamp_s
        MV    [vely],BA
        RET
steer5: MV    A,[pwr_f]         ; 滑空: タイマ 2 回に 1 回、重力で下へ速くなる
        XOR   A,1
        MV    [pwr_f],A
        JRZ   steer6
        MV    BA,[vely]
        MV    I,GRAV
        ADD   BA,I
        MV    I,VDM
        CALL  clamp_s
        MV    [vely],BA
steer6: RET

; BA を -I〜I に（符号付き）
clamp_s:
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRNZ  clamp_s1
        MV    (BP+mt),I         ; 正: I より大きければ I
        SUB   BA,I
        MV    BA,(BP+tq)
        JRC   clamp_s9
        MV    BA,(BP+mt)
        RET
clamp_s1:
        ADD   BA,I              ; 負: -I より小さければ -I
        MV    BA,(BP+tq)
        JRC   clamp_s9
        MV    BA,0
        SUB   BA,I
clamp_s9:
        RET

; ---- 動く（タイマ 1 回分）: 位置と壁 ----
move_tick:
        MV    BA,[plx]          ; x += 速さ - 流される量
        MV    I,[velx]
        ADD   BA,I
        MV    I,[dfx]
        SUB   BA,I
        MV    I,LIMX
        CALL  wall_hit
        JRNC  move1
        MV    [plx],BA          ; 壁: 少し跳ね返る（内側へ BOUNCE の速さ）
        MV    (BP+tq),BA
        MV    BA,BOUNCE
        TEST  (BP+tq+1),$80
        JRNZ  move1a
        MV    BA,$10000-BOUNCE
move1a: MV    [velx],BA
        JR    move2
move1:  MV    [plx],BA
move2:  MV    BA,[ply]
        MV    I,[vely]
        ADD   BA,I
        MV    I,[dfy]
        SUB   BA,I
        MV    I,LIMY
        CALL  wall_hit
        JRNC  move3
        MV    [ply],BA          ; 天井、床: 少し跳ね返る
        MV    (BP+tq),BA
        MV    BA,BOUNCE/2
        TEST  (BP+tq+1),$80
        JRNZ  move3a
        MV    BA,$10000-BOUNCE/2
move3a: MV    [vely],BA
        JR    wall_tick
move3:  MV    [ply],BA

; 壁（上下左右）: こすれ始めてから WALL_GRACE たつと、こすれている間ダメージ。
; 跳ね返って離れても、WALL_GAP より早くまた当たれば、続けてこすれていることにする
wall_tick:
        MV    A,[wl_f]
        CMP   A,0
        JRZ   wall_tick2
        MV    A,0               ; このタイマで当たった
        MV    [wl_f],A
        MV    [wl_gap],A
        MV    A,[wl_run]
        CMP   A,WALL_GRACE
        JRC   wall_tick4
        MV    A,D_WALL
        JP    add_damage
wall_tick2:
        MV    A,[wl_gap]      ; 当たっていない
        CMP   A,WALL_GAP
        JRNC  wall_tick3
        INC   A
        MV    [wl_gap],A
        MV    A,[wl_run]
        CMP   A,WALL_GRACE
        JRNC  wall_tick9
wall_tick4:
        INC   A
        MV    [wl_run],A
wall_tick9:
        RET
wall_tick3:
        MV    A,0               ; 離れて WALL_GAP たった: こすれるのは終わり
        MV    [wl_run],A
        RET

; ---- 進む（1 コマに 1 回、速さ × nt）: 位置、マスの番号、物、seg の終わり、分かれ道 ----
advance:
        MV    A,[nt]
        MV    (BP+cnt2),A
        MV    A,[speed]
        MV    (BP+tq),A
        MV    (BP+tq+1),0
        MV    I,(BP+tq)
        MV    BA,0
advance1:
        ADD   BA,I
        DEC   (BP+cnt2)
        JRNZ  advance1
        MV    I,BA
        MV    BA,[seg_off]
        MV    (BP+mt),BA        ; 前の位置
        ADD   BA,I
        MV    [seg_off],BA
        ADD   BA,BA             ; マスの番号 += 新しい位置 ÷ 128 - 前の位置 ÷ 128
        EX    A,B
        MV    (BP+vt0),A
        MV    BA,(BP+mt)
        ADD   BA,BA
        EX    A,B
        MV    (BP+vt0+1),A
        MV    A,(BP+vt0)
        SUB   A,(BP+vt0+1)
        MV    (BP+vt0),A
        MV    A,[gstep]
        ADD   A,(BP+vt0)
        MV    [gstep],A
        CALL  pass_objs         ; この seg の物
        MV    A,[fstate]
        CMP   A,FS_FLY
        JRNZ  move9
        ; seg の終わりか
move5:  MV    X,[cur_seg]
        MV    A,[X]
        MV    (BP+tq+1),A       ; 長さ × 128
        MV    (BP+tq),0
        MV    BA,(BP+tq)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,BA
        MV    BA,[seg_off]
        SUB   BA,I
        JRC   move8
        MV    (BP+mv),BA        ; 次の seg での位置
        CALL  pillar_hit        ; 分かれ目の柱に当たったか
        MV    X,[cur_seg]
        CALL  next_of
        CMP   (BP+vnx+2),0
        JRNZ  move7
        CMP   (BP+vnx+1),0
        JRNZ  move7
        CMP   (BP+vnx),2
        JRNC  move7
move6:  MV    A,FS_DEAD
        CMP   (BP+vnx),0
        JRZ   move6a
        MV    A,FS_GOAL
move6a: MV    [fstate],A
        RET
move7:  MV    BA,(BP+mv)
        MV    [seg_off],BA
        MV    X,(BP+vnx)
        MV    [cur_seg],X
        MV    Y,[X+11]
        MV    [cur_obj],Y
        CALL  drift_calc
        MV    X,[cur_seg]       ; 横風の区間に入った: 知らせ
        MV    A,[X+3]
        TEST  A,$08
        JRZ   move7b
        MV    X,s_xwr
        TEST  A,$40
        JRZ   move7a
        MV    X,s_xwl
move7a: CALL  set_msg
move7b:
        ; 物を通り過ぎたか（マス × 128 ≦ 位置）
pass_objs:
move8:  MV    X,[cur_obj]
        MV    A,[X]
        CMP   A,$FF
        JRZ   move9
        MV    (BP+tq+1),A       ; マス × 128
        MV    (BP+tq),0
        MV    BA,(BP+tq)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,BA
        MV    BA,[seg_off]
        SUB   BA,I
        JRC   move9
        CALL  obj_pass
        MV    X,[cur_obj]
        MV    A,4
        ADD   X,A
        MV    [cur_obj],X
        JR    move8
move9:  RET

; 分かれ目の柱: 左右の分かれ道で |x| < PILW、上下で |y| < PILH なら当たり（板と同じダメージ）
pillar_hit:
        MV    X,[cur_seg]
        MV    A,[X+3]
        AND   A,7
        JRZ   pillar_hit9
        CMP   A,3
        JRNC  pillar_hit1
        MV    BA,[plx]
        MV    I,PILW
        JR    pillar_hit2
pillar_hit1:
        MV    BA,[ply]
        MV    I,PILH
pillar_hit2:
        CALL  near_chk
        JRC   pillar_hit9
        JP    obj_hit
pillar_hit9:
        RET

; BA = 位置。-I〜I の外なら寄せて C = 1、wl_f = 1（壁にこすれた。ダメージは wall_tick）
wall_hit:
        CALL  clamp_s
        CMPW  (BP+tq),BA
        JRZ   wall_hit9
        MV    (BP+mv),BA
        MV    A,1
        MV    [wl_f],A
        MV    BA,(BP+mv)
        SC
        RET
wall_hit9:
        RC
        RET

; ダメージ += A（DMAX で墜落）。受けたら、しばらく（HEALW）戻らない
add_damage:
        MV    (BP+tq),A
        MV    A,HEALW
        MV    [heal_wait],A
        MV    A,[damage]
        ADD   A,(BP+tq)
        JRC   add_damage1
        CMP   A,DMAX
        JRC   add_damage2
add_damage1:
        MV    A,FS_CRASH
        MV    [fstate],A
        MV    A,DMAX
add_damage2:
        MV    [damage],A
        MV    A,1
        MV    [dmg_dirty],A
        RET

; ---- X の物の種類を A に（1〜13。難易度の印を除く）。この難易度では出さない物なら C = 1 ----
; 種類のバイトのビット 6〜7 は、板を出す難易度（0 全部、1 NORMAL から、2 HARD だけ）。
; 比べる数（obj_lim の CMP の数）は fly_init で書き換える
obj_type:
        MV    A,[X+1]
obj_lim:
        CMP   A,64
        JRNC  obj_type9
        AND   A,$3F
        RC
        RET
obj_type9:
        SC
        RET
lim_tab: DB   64,128,192        ; EASY、NORMAL、HARD

; ---- X の物を通り過ぎた ----
obj_pass:
        CALL  obj_type
        JRC   obj_pass9         ; この難易度では出ない
        CMP   A,1
        JRZ   obj_ring
        CMP   A,6
        JRNZ  obj_pass2
; リング: 輪の内側（中心から縦横とも RING_R 未満）を通れば、得点とダメージが戻る
obj_ring:
        MV    (BP+vot),A
        MV    A,[X+2]
        CALL  sext
        ADD   BA,BA
        MV    I,[plx]
        SUB   BA,I
        MV    I,RING_R
        CALL  near_chk
        JRC   obj_ring9
        MV    A,[X+3]
        CALL  sext
        ADD   BA,BA
        MV    I,[ply]
        SUB   BA,I
        MV    I,RING_R
        CALL  near_chk
        JRC   obj_ring9
        MV    BA,$1000          ; 1000 点（裏ルートは 3000 点）
        MV    X,s_ring
        CMP   (BP+vot),6
        JRNZ  obj_ring1
        MV    BA,$3000
        MV    X,s_sring
obj_ring1:
        PUSHS X
        CALL  add_score
        POPS  X
        CALL  set_msg
        MV    A,[damage]        ; ダメージ - RING_HEAL（0 まで）
        SUB   A,RING_HEAL
        JRNC  obj_ring2
        MV    A,0
obj_ring2:
        MV    [damage],A
        MV    A,1
        MV    [dmg_dirty],A
obj_ring9:
        RET
obj_pass2:
        CMP   A,8
        JRNC  obj_block
        ; アイテム: 近ければ取る（横と縦の差がどちらも 96 未満）
        MV    (BP+vot),A
        MV    A,[X+2]
        CALL  sext
        ADD   BA,BA
        MV    I,[plx]
        SUB   BA,I
        MV    I,96
        CALL  near_chk
        JRC   obj_pass9
        MV    A,[X+3]
        CALL  sext
        ADD   BA,BA
        MV    I,[ply]
        SUB   BA,I
        MV    I,96
        CALL  near_chk
        JRC   obj_pass9
        MV    BA,$0100
        CALL  add_score
        MV    A,(BP+vot)
        CMP   A,2
        JRNZ  obj_item3
        MV    A,[damage]        ; テープ: ダメージ - 80
        SUB   A,80
        JRNC  obj_item2a
        MV    A,0
obj_item2a:
        MV    [damage],A
        MV    A,1
        MV    [dmg_dirty],A
        MV    X,s_tape
        JR    obj_item8
obj_item3:
        CMP   A,4
        JRNZ  obj_item5
        MV    A,WINDLEN          ; 追い風
        MV    [wind_t],A
        MV    X,s_wind
        JR    obj_item8
obj_item5:
        MV    BA,MAPLEN          ; 地図
        MV    [map_t],BA
        MV    X,s_map
obj_item8:
        CALL  set_msg
        RET
obj_pass9:
        RET
; 板: ふさぐ所に重なればダメージ
obj_block:
        MV    (BP+vot),A
        CMP   A,8               ; top: y < PLH
        JRNZ  obj_block1
        MV    BA,[ply]
        MV    I,PLH
        JR    obj_block_lt
obj_block1:
        CMP   A,9               ; bottom: y > -PLH → -y < PLH
        JRNZ  obj_block2
        MV    BA,[ply]
        JR    obj_block_gt
obj_block2:
        CMP   A,10              ; left: x < PLW
        JRNZ  obj_block3
        MV    BA,[plx]
        MV    I,PLW
        JR    obj_block_lt
obj_block3:
        CMP   A,11              ; right
        JRNZ  obj_block4
        MV    BA,[plx]
        JR    obj_block_gt
obj_block4:
        CMP   A,12              ; hbar: |y| < 64 + PLH
        JRNZ  obj_block5
        MV    BA,[ply]
        MV    I,64+PLH
        CALL  near_chk
        JRC   obj_pass9
        JR    obj_hit
obj_block5:                     ; vbar: |x| < 64 + PLW
        MV    BA,[plx]
        MV    I,64+PLW
        CALL  near_chk
        JRC   obj_pass9
        JR    obj_hit
obj_block_gt:                   ; BA > -I ⇔ -BA < I
        MV    I,BA
        MV    BA,0
        SUB   BA,I
        MV    I,PLW
        CMP   (BP+vot),9
        JRNZ  obj_block_lt
        MV    I,PLH
obj_block_lt:                   ; BA < I（符号付き）なら当たり
        SUB   BA,I
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRZ   obj_pass9
obj_hit:
        MV    A,D_BLOCK
        CALL  add_damage
        MV    A,20
        MV    [hit_t],A
        MV    A,FX_FRAMES       ; 白黒の点滅と揺れ
        MV    [fx_n],A
        MV    X,s_crash
        CALL  set_msg
        JP    snd_hit

; |BA| < I なら C = 0（近い）、そうでなければ C = 1
near_chk:
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRZ   near_chk1
        MV    (BP+mt),I
        MV    I,BA
        MV    BA,0
        SUB   BA,I
        MV    I,(BP+mt)
near_chk1:
        SUB   BA,I
        JRC   near_chk2         ; |BA| < I
        SC
        RET
near_chk2:
        RC
        RET

; ---- タイマ: 追い風、地図、当たった後、速さ ----
timers: MV    A,[nt]
        MV    (BP+tq),A
        MV    A,[wind_t]
        SUB   A,(BP+tq)
        JRNC  timers1
        MV    A,0
timers1:
        MV    [wind_t],A
        MV    (BP+tq+1),A
        MV    A,[base_spd]      ; 速さ（追い風の間は 1.5 倍）
        CMP   (BP+tq+1),0
        JRZ   timers2
        MV    (BP+tq+1),A
        RC
        SHR   A
        ADD   A,(BP+tq+1)
timers2:
        MV    [speed],A
        MV    A,[hit_t]
        SUB   A,(BP+tq)
        JRNC  timers3
        MV    A,0
timers3:
        MV    [hit_t],A
        MV    A,[heal_wait]     ; 回復: 最後にダメージを受けてから HEALW 回たつまでは戻らない
        SUB   A,(BP+tq)
        JRNC  timers3a
        MV    A,0
timers3a:
        MV    [heal_wait],A
        CMP   A,0
        JRNZ  timers3b
        MV    A,[heal_t]        ; タイマ HEALN 回ごとに、ダメージを 1 戻す（HEALMIN までしか戻らない）
        ADD   A,(BP+tq)
        MV    [heal_t],A
        CMP   A,HEALN
        JRC   timers3b
        SUB   A,HEALN
        MV    [heal_t],A
        MV    A,[damage]
        CMP   A,HEALMIN+1
        JRC   timers3b
        DEC   A
        MV    [damage],A
        MV    A,1
        MV    [dmg_dirty],A
timers3b:
        MV    (BP+tq+1),0       ; 地図（2 バイト）
        MV    I,(BP+tq)
        MV    BA,[map_t]
        SUB   BA,I
        JRNC  timers4
        MV    BA,0
timers4:
        MV    [map_t],BA
        RET

; ---- 紙飛行機の形: 左右に動いていれば傾け、上下に動いていれば上向き、下向き ----
plane_pose:
        MV    BA,[velx]
        MV    I,5
        CALL  near_chk          ; |vx| < 5 ならまっすぐ
        JRNC  plane_pose2
        MV    A,1
        TEST  (BP+tq+1),$80
        JRNZ  plane_pose9
        MV    A,2
        JR    plane_pose9
plane_pose2:
        MV    BA,[vely]
        MV    I,4
        CALL  near_chk
        MV    A,0
        JRNC  plane_pose9
        MV    A,3
        TEST  (BP+tq+1),$80
        JRNZ  plane_pose9
        MV    A,4
plane_pose9:
        MV    [plane_fr],A
        RET

; ---- 案内: 次の分かれ道の矢印。ARROW_D（地図の間は倍）より近ければ出す ----
guide:  MV    X,[cur_seg]
        MV    A,[X]             ; d = 長さ × 128 - 位置
        MV    (BP+tq+1),A
        MV    (BP+tq),0
        MV    BA,(BP+tq)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,[seg_off]
        SUB   BA,I
        MV    (BP+vt0),BA
        MV    BA,ARR_DIST        ; 出す距離
        MV    I,[map_t]
        MV    (BP+tq),I
        CMP   (BP+tq),0
        JRNZ  guide0
        CMP   (BP+tq+1),0
        JRZ   guide0a
guide0: ADD   BA,BA
guide0a:
        MV    (BP+vt1),BA
        MV    (BP+cnt2),4
guide1: MV    A,[X+4]           ; この seg の終わりに矢印があるか
        CMP   A,0
        JRNZ  guide5
        MVP   (BP+vnx),[X+5]    ; なければまっすぐ先へ
        CMP   (BP+vnx+2),0
        JRNZ  guide2
        CMP   (BP+vnx+1),0
        JRNZ  guide2
        JR    guide8            ; 行き止まり、出口
guide2: MV    X,(BP+vnx)
        MV    A,[X]
        MV    (BP+tq+1),A
        MV    (BP+tq),0
        MV    BA,(BP+tq)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,(BP+vt0)
        ADD   BA,I
        JRC   guide8
        MV    (BP+vt0),BA
        DEC   (BP+cnt2)
        JRNZ  guide1
        JR    guide8
guide5: MV    (BP+tq),A         ; 近ければ出す
        MV    BA,(BP+vt0)
        MV    I,(BP+vt1)
        SUB   BA,I
        JRNC  guide8
        MV    A,(BP+tq)
        JR    guide9
guide8: MV    A,0
guide9: MV    (BP+tq),A
        CALL  obst_near         ; 横に広がる板が近ければ、そちらの案内を先に出す
        MV    A,[arrow]
        CMP   (BP+tq),A
        JRZ   guide10
        MV    A,(BP+tq)
        MV    [arrow],A
        MV    A,1
        MV    [arrow_dirty],A
        CMP   (BP+tq),0         ; 新しい矢印が出た: 警告の音
        JRZ   guide10
        MV    BA,(BP+vt0)
        MV    [arrow_d],BA
        JP    snd_warn
guide10:
        MV    BA,(BP+vt0)
        MV    [arrow_d],BA
        RET

; ---- 横に広がる板（上半分、下半分、真ん中の横棒）が OBST_D より近ければ、よける向きの案内 ----
; (tq) = 6（上を越える: 下半分、横棒）か 7（下をくぐる: 上半分）、(vt0) = 板までの距離。
; いまの seg と、その先の seg の物を見る（分かれ道のある seg では、先の seg は見ない）
obst_near:
        MV    BA,0              ; base = -位置（いまの seg）
        MV    I,[seg_off]
        SUB   BA,I
        MV    (BP+mv),BA
        MV    X,[cur_obj]
        CALL  obst_scan
        JRNC  obst_near9
        MV    X,[cur_seg]       ; 分かれ道のある seg なら、先は見ない（分かれ道の矢印を出す）
        MV    A,[X+3]
        AND   A,7
        JRNZ  obst_near9
        MV    A,[X]             ; まっすぐ先の seg: base = 長さ × 128 - 位置
        MV    (BP+mt+1),A
        MV    (BP+mt),0
        MV    BA,(BP+mt)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,[seg_off]
        SUB   BA,I
        MV    (BP+mv),BA
        MV    I,OBST_D
        SUB   BA,I
        JRNC  obst_near9
        MVP   (BP+vnx),[X+5]
        CMP   (BP+vnx+2),0
        JRZ   obst_near9
        MV    X,(BP+vnx)
        MV    X,[X+11]
        CALL  obst_scan
obst_near9:
        RET
; X = 物の表、(mv) = base。距離 = マス × 128 + base。見つかれば C = 0
obst_scan:
        MV    A,[X]
        CMP   A,$FF
        JRZ   obst_scan8
        MV    (BP+mt+1),A       ; マス × 128 + base
        MV    (BP+mt),0
        MV    BA,(BP+mt)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,(BP+mv)
        ADD   BA,I
        MV    (BP+mt),BA
        MV    I,OBST_D
        SUB   BA,I
        JRNC  obst_scan8        ; ここより先は遠い
        CALL  obj_type
        JRC   obst_scan0        ; この難易度では出ない
        CMP   A,8               ; 上半分: 下をくぐる
        JRZ   obst_scan2
        CMP   A,9               ; 下半分、横棒: 上を越える
        JRZ   obst_scan1
        CMP   A,12
        JRZ   obst_scan1
obst_scan0:
        MV    A,4               ; ほかの物は飛ばす
        ADD   X,A
        JR    obst_scan
obst_scan1:
        MV    A,6
        JR    obst_scan3
obst_scan2:
        MV    A,7
obst_scan3:
        MV    (BP+tq),A
        MV    BA,(BP+mt)
        MV    (BP+vt0),BA
        RC
        RET
obst_scan8:
        SC
        RET

; ---- 得点を足す: BA = 足す数（BCD 4 桁） ----

add_score:
        MV    (BP+bcd_b+4),A
        MV    A,B
        MV    (BP+bcd_b+3),A
        MV    (BP+bcd_b+2),0
        MV    (BP+bcd_b+1),0
        MV    (BP+bcd_b),0
        MV    I,5
        MVL   (BP+bcd_a),[score]
        RC
        MV    I,5
        DADL  (BP+bcd_a+4),(BP+bcd_b+4)
        MV    I,5
        MVL   [score],(BP+bcd_a)
        MV    A,1
        MV    [score_dirty],A
        RET

; 知らせ: X = 文字列（小さい字、トンネルの所の 0 行目）
set_msg:
        MV    [msg_ptr],X
        MV    A,40
        MV    [msg],A
        MV    A,1
        MV    [msg_new],A
        RET
