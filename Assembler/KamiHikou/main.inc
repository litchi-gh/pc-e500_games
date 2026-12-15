; main.inc: 1 ステージを飛ぶ流れ、変数、絵と表（kamihikou.asm から INCLUDE する）

; ---- 始める: 内部 RAM の退避、BP = 0 ----
setup:  CALL  game_start
        CALL  pico_init         ; PokePicoI/F のコントローラ（なければ本体のキーだけ）
        MV    A,($EC)
        MV    [save_bp],A
        MV    ($EC),0
        MV    (BP+tinv),0
        MV    (BP+ticks),0
        MV    (BP+lcur),$FF     ; 線のループの命令を最初に書き換えさせる
        CALL  set_indicators    ; 画面の上の記号を RUN と BUSY だけに
        MV    (ZERO),0          ; 0 を 32 バイトに広げる（前から順に写る）
        MV    I,31
        MVL   (ZERO+1),(ZERO)
        RET

new_game:
        MV    A,0
        MV    [stage],A
        MV    X,score
        MV    IL,5
new_game1:
        MV    [X++],A
        DEC   IL
        JRNZ  new_game1
        RET

; ---- 1 ステージを飛ぶ。戻ると fstate が FS_GOAL（出口）か、それ以外（ゲームオーバー）。ON/BRK なら C = 1 ----
fly_stage:
        MV    A,SC_FLY
        MV    [scene],A
        CALL  fly_init
        CALL  make_back
        MV    A,[demo]
        CMP   A,0
        JRNZ  fly_stage1
        MV    A,2*TPS           ; READY の後に飛び出す
        MV    [cdown],A
        MV    X,s_ready
        CALL  set_msg
        MV    A,90
        MV    [msg],A
fly_stage1:  CALL  pad_game
        TEST  (pad_now),PAD_BREAK
        JPNZ  fs_brk
        MV    A,[count]
        INC   A
        MV    [count],A
        MV    A,[demo]
        CMP   A,0
        JRZ   fly_stage1b
        TEST  (pad_new),PAD_A   ; タイトルの後ろで飛んでいる: SPACE で戻る
        JPNZ  fs_hit
        MV    A,[msg]           ; PUSH SPACE を出し続ける
        CMP   A,2
        JRNC  fly_stage1a
        MV    X,s_push
        CALL  set_msg
fly_stage1a:
        MV    A,[demo_t]
        DEC   A
        MV    [demo_t],A
        JPZ   fs_end
        CALL  autopilot
        JR    fly_stage2
fly_stage1b:
        CMP   [autofly],0       ; テスト用: 自動で飛ぶ
        JRZ   fly_stage2
        CALL  autopilot
fly_stage2:  MV    A,[cdown]
        CMP   A,0
        JRZ   fly_stage3
        MV    (BP+tq),A
        MV    A,[nt]
        MV    (BP+tq+1),A
        MV    A,(BP+tq)
        SUB   A,(BP+tq+1)
        JRNC  fly_stage2a
        MV    A,0
fly_stage2a: MV    [cdown],A
        CMP   A,0
        JRNZ  fly_stage4
        MV    X,s_go
        CALL  set_msg
        JR    fly_stage4
fly_stage3:  MV    A,[fstate]
        CMP   A,FS_FLY
        JRNZ  fly_stage3a
        CALL  fly
        MV    A,[fstate]
        CMP   A,FS_FLY
        JRZ   fly_stage4
        CALL  fly_end           ; 着いた、ぶつかった
        JR    fly_stage4
fly_stage3a: MV    A,[end_t]
        DEC   A
        MV    [end_t],A
        JPZ   fs_end
        MV    A,[fstate]        ; ゲームオーバー: 紙飛行機がくしゃくしゃになって消える
        CMP   A,FS_GOAL
        JRZ   fly_stage4
        MV    A,[end_t]         ; 形 = 5 + (60 - end_t) ÷ 4（10 で消える）
        MV    (BP+tq),A
        MV    A,60
        SUB   A,(BP+tq)
        RC
        SHR   A
        RC
        SHR   A
        ADD   A,5
        CMP   A,11
        JRC   fly_stage3b
        MV    A,10
fly_stage3b:
        MV    (BP+tq),A         ; 形が変わったら、しおしおの音を 1 つ
        MV    A,[plane_fr]
        CMP   (BP+tq),A
        JRZ   fly_stage4
        MV    A,(BP+tq)
        MV    [plane_fr],A
        CALL  snd_wilt
fly_stage4:  CALL  guide
        CALL  build
        CALL  render
        CALL  draw_xwind
        CALL  draw_plane
        CALL  show_msg
        CALL  hit_fx            ; 障害物に当たった: 白黒の点滅と揺れ
        CALL  draw_hud
        CALL  show
        CALL  frame_wait
        JP    fly_stage1
fs_hit:
        MV    A,1
        MV    [demo_hit],A
fs_end:
        CALL  snd_stop
        RC
        RET
fs_brk:
        CALL  snd_stop
        SC
        RET

; 飛び終わった: 知らせと音
fly_end:
        MV    A,60
        MV    [end_t],A
        MV    A,[fstate]
        CMP   A,FS_GOAL
        JRNZ  fly_end1
        MV    X,s_goal
        CALL  set_msg
        RET
fly_end1:
        MV    X,s_dead
        CMP   A,FS_DEAD
        JRZ   fly_end2
        MV    X,s_crash
fly_end2:
        CALL  set_msg
        JP    snd_hit

; ---- キーを読む: pad_read に、テンキーの 4（左）と 6（右）を足す ----
pad_game:
        CALL  pico_read
        MV    (KOL),$20         ; KO5: 4 は KI5
        NOP
        TEST  (KI),$20
        JRZ   pad_game1
        OR    (pad_now),PAD_LEFT
pad_game1:
        MV    (KOL),$80         ; KO7: 6 は KI5
        NOP
        TEST  (KI),$20
        JRZ   pad_game2
        OR    (pad_now),PAD_RIGHT
pad_game2:
        MV    (KOL),0
        MV    A,(pad_old)
        XOR   A,$FF
        AND   A,(pad_now)
        MV    (pad_new),A
        RET

; ---- 自動で飛ぶ（タイトルの後ろ）: 矢印の側へ寄り、ないときは真ん中へ ----
autopilot:
        MV    (pad_now),0
        MV    BA,0              ; 目標の x、y
        MV    [ap_x],BA
        MV    [ap_y],BA
        MV    A,[arrow]         ; 矢印の側へ
        MV    (BP+tq),A
        MV    BA,$10000-150
        CMP   (BP+tq),1
        JRNZ  autopilot1
        MV    [ap_x],BA
autopilot1:
        CMP   (BP+tq),3
        JRNZ  autopilot2
        MV    [ap_y],BA
autopilot2:
        MV    BA,150
        CMP   (BP+tq),2
        JRNZ  autopilot3
        MV    [ap_x],BA
autopilot3:
        CMP   (BP+tq),4
        JRNZ  autopilot3a
        MV    [ap_y],BA
autopilot3a:
        MV    X,[cur_obj]       ; 6 マスより近くに板があれば、空いている側へ
        MV    A,[X]
        CMP   A,$FF
        JRZ   autopilot4
        MV    (BP+tq+1),A       ; 板までの距離 = マス × 128 - 位置
        MV    (BP+tq),0
        MV    BA,(BP+tq)
        RC
        EX    A,B
        SHR   A
        EX    A,B
        SHR   A
        MV    I,[seg_off]
        SUB   BA,I
        MV    I,768
        SUB   BA,I
        JRNC  autopilot4
        CALL  obj_type          ; この難易度では出ない板は気にしない
        JRC   autopilot4
        CMP   A,1               ; リング: 輪の真ん中を狙う
        JRZ   autopilot3c
        CMP   A,6
        JRNZ  autopilot3d
autopilot3c:
        MV    A,[X+2]
        CALL  sext
        ADD   BA,BA
        MV    [ap_x],BA
        MV    A,[X+3]
        CALL  sext
        ADD   BA,BA
        MV    [ap_y],BA
        JR    autopilot4
autopilot3d:
        SUB   A,8
        JRC   autopilot4
        ADD   A,A               ; 板の種類ごとの目標（x、y の表）
        ADD   A,A
        MV    X,ap_tab
        ADD   X,A
        MV    BA,[X]
        MV    [ap_x],BA
        MV    BA,[X+2]
        MV    [ap_y],BA
autopilot4:
        MV    BA,[plx]          ; x: 目標との差で 4 か 6
        MV    I,[ap_x]
        SUB   BA,I
        MV    I,24
        CALL  near_chk
        JRNC  autopilot5
        TEST  (BP+tq+1),$80
        JRZ   autopilot4a
        OR    (pad_now),PAD_RIGHT
        JR    autopilot5
autopilot4a:
        OR    (pad_now),PAD_LEFT
autopilot5:
        MV    BA,[ply]          ; y: 目標より下なら SPACE
        MV    I,[ap_y]
        SUB   BA,I
        MV    (BP+tq),BA
        TEST  (BP+tq+1),$80
        JRNZ  autopilot6
        OR    (pad_now),PAD_A
autopilot6:
        RET
; 板をよける目標（x、y）: top、bottom、left、right、hbar（上へ）、vbar
ap_tab: DW    0,120, 0,$10000-120, 120,0, $10000-120,0, 0,$10000-150, 150,0

        INCLUDE "screens.inc"
        INCLUDE "fly.inc"
        INCLUDE "view.inc"
        INCLUDE "objects.inc"
        INCLUDE "draw.inc"
        INCLUDE "hud.inc"
        INCLUDE "lcd_fast.inc"
        INCLUDE "sound.inc"

; ---- 外部メモリの変数 ----
stage:  DB    0                 ; 0〜3
score:  DS    5                 ; 得点（BCD、上の桁が先）
st_name: DS   3
st_sub: DS    3
base_spd: DB  0                 ; ステージの速さ
demo:   DB    0                 ; 1 = 自動で飛ぶ（タイトルの後ろ）
demo_t: DB    0
autofly: DB   0                 ; 1 = 自動で飛ぶ（テスト用）
level:  DB    1                 ; 難易度: 0 EASY、1 NORMAL、2 HARD（速さ - 2、± 0、+ 2）
count:  DB    0                 ; コマの数
nt:     DB    MINTICK           ; 前のコマにかかったタイマの回数
frames: DW    0                 ; コマの数の合計（速さを測る）
tick_total: DW 0                ; タイマの回数の合計
save_bp: DB   0
nbuf:   DS    11
ap_x:   DW    0
ap_y:   DW    0
; 飛ぶ（fly_vars〜fly_vars_end は fly_init で 0 にする）
fly_vars:
fstate: DB    0
end_t:  DB    0
cdown:  DB    0
cur_seg: DP   0                 ; いまの seg
cur_obj: DP   0                 ; いまの seg の、まだ通り過ぎていない物
seg_off: DW   0                 ; seg の中の位置
gstep:  DB    0                 ; マスの番号（下位 8 ビット）
plx:    DW    0                 ; 自分の位置（トンネルの中心から）
ply:    DW    0
velx:   DW    0                 ; 速さ
vely:   DW    0
dfx:    DW    0                 ; カーブで流される量
dfy:    DW    0
speed:  DB    0
pwr_f:  DB    0                 ; 滑空の重力をタイマ 2 回に 1 回にする
damage: DB    0
dmg_dirty: DB 0
score_dirty: DB 0
wind_t: DB    0
map_t:  DW    0
map_n:  DB    0
hit_t:  DB    0
fx_n:   DB    0                 ; 障害物に当たった効果（白黒の点滅と揺れ）の残りのコマ
hold_h: DW    0                 ; 上昇の音のいまの高さ（半周期）
hold_b: DW    0                 ; このコマに鳴らす長さ
wl_f: DB    0                 ; 1 = このタイマで壁にこすれた
wl_gap: DB  0                 ; 壁から離れていたタイマの回数
wl_run: DB  0                 ; 壁にこすれ始めてからのタイマの回数（WALL_GRACE まで）
xw_pos: DB    0                 ; 横風の筋の位置
heal_wait: DB 0                 ; ダメージが戻り始めるまで（タイマの回数）
heal_t: DB    0
plane_fr: DB  0
bgm_p:  DS    3                 ; 繰り返す曲（難易度の画面）: 次の音
bgm_h:  DW    0                 ; 今の音の半周期（0 = 休符）
bgm_n:  DW    0                 ; 今の音の残り
bgm_w:  DW    0                 ; 止めている半周期の残り（サイクル）
arrow:  DB    0                 ; いま出している矢印
arrow_d: DW   0                 ; 分かれ道までの距離
arrow_dirty: DB 0
hud_last: DS  4
fly_n:  DB    0
msg:    DB    0                 ; 知らせの残りコマ
msg_ptr: DP   0
msg_new: DB   0                 ; 1 = 新しい知らせ（字を描く）
msg_x:  DB    0
msg_w:  DB    0
fly_vars_end:
; トンネル
nslice: DB    0                 ; 描くスライスの数
near_end: DB  0
curvy:  DB    0                 ; 1 = 見えている所にカーブがある
vseg:   DP    0
vobj:   DP    0
vsl:    DP    0
slices: DS    NSL*SLSZ
msg_img: DS   VW                ; 知らせの絵（0 行目）
screen: DS    960               ; 仮想画面（240 × 32）

; ---- 絵、字、表 ----
font_s: INCBIN "font_s.bin"
title_pic: INCBIN "title.bin"
title_g: INCBIN "title_g.bin"
        INCLUDE "tables.inc"
        INCLUDE "sprites.inc"
        INCLUDE "maps.inc"
        INCLUDE "text.inc"
        INCLUDE "sound_data.inc"

        INCLUDE "game.inc"
        INCLUDE "pad.inc"
        INCLUDE "pad_pico.inc"
        INCLUDE "random.inc"
