; defs.inc: 決まった数と内部 RAM の変数（kamihikou.asm から INCLUDE する）

; ---- 決まった数 ----
VL      EQU   42                ; トンネルを描く所（x）。左右は計器（左 0〜40、右 187〜239）
VR      EQU   185
VW      EQU   VR-VL+1           ; 144
CX      EQU   114               ; トンネルの中心
CY      EQU   16
NSL     EQU   8                 ; スライスの数
STEP    EQU   128               ; 1 マスの奥行き
PW      EQU   19                ; 紙飛行機の幅
MINTICK EQU   2                 ; 1 コマの最短（16 ミリ秒の 2 回）
TPS     EQU   62                ; 1 秒のタイマの回数
STAGES  EQU   4                 ; ステージの数
; いまの画面（scene）
SC_TITLE EQU  1
SC_INTRO EQU  2
SC_FLY  EQU   3
SC_CLEAR EQU  4
SC_OVER EQU   5
SC_END  EQU   6

; ---- 内部 RAM の変数（BP = 0 にして (BP+n) で使う） ----
; 描く（draw.inc）
msk     EQU   $00
msk2    EQU   $01
cnt     EQU   $02
rows    EQU   $03
xl      EQU   $04
err     EQU   $05
lx0     EQU   $06
ly0     EQU   $07
ldx     EQU   $08               ; 2
ldy     EQU   $0A               ; 2
lcur    EQU   $0C               ; いまの線のループの向き（命令を書き換えた向き）
lfl     EQU   $0E               ; 線の向き（ビット 0 左、1 上）
side    EQU   $0F
qx      EQU   $10
qx2     EQU   $11
qy      EQU   $12
qy2     EQU   $13
hdot    EQU   $14
vpat    EQU   $15
rsl     EQU   $16
rsr     EQU   $17
tq      EQU   $18               ; 作業用（2）
ma      EQU   $1A
mb      EQU   $1B
mt      EQU   $1C               ; 2
mv      EQU   $1E               ; 2
; 20h〜22h は pad.inc
msgn    EQU   $23
mr      EQU   $24               ; 2
ax      EQU   $26               ; 2
ay      EQU   $28
bx      EQU   $2A
by      EQU   $2C
rx0     EQU   $2E
rx1     EQU   $30
ry0     EQU   $32
ry1     EQU   $34
; トンネル（view.inc）
vph     EQU   $36
vm      EQU   $37
vz      EQU   $38               ; 2
vgs     EQU   $3A
vk      EQU   $3B
vc      EQU   $3C
vd      EQU   $3D
vt2     EQU   $3E
vzi     EQU   $3E               ; スライスを作る間は z ÷ 8
vdbl    EQU   $16               ; スライスを作る間: 2 回曲げる途中（rsl の所を使う）
; 3Fh は game.inc
vt0     EQU   $40               ; 2
vt1     EQU   $42               ; 3
vnx     EQU   $45               ; 3
; 字、音
tx      EQU   $48
trow    EQU   $49
tinv    EQU   $4A
tch     EQU   $4B
tval    EQU   $4C               ; 2
mtmp    EQU   $4E
sel     EQU   $4F
bcd_a   EQU   $50               ; 5（得点の計算。上の桁が先）
bcd_b   EQU   $55               ; 5
snd_h   EQU   $5A               ; 2
snd_n   EQU   $5C               ; 2
; トンネル（続き）
vX      EQU   $60               ; 2
vdX     EQU   $62
vY      EQU   $64
vdY     EQU   $66
vsx     EQU   $68
vsy     EQU   $6A
vhx     EQU   $6C
vhy     EQU   $6E
vhy4    EQU   $70
vfl     EQU   $71
vcx     EQU   $72
vcy     EQU   $73
vvis    EQU   $74
vpv     EQU   $75
vp      EQU   $76               ; 3
ux      EQU   $79               ; 2
bcx     EQU   $79               ; スライスを作る間は seg のカーブ（2）
bcxh    EQU   $7B
bcy     EQU   $81
bcyh    EQU   $83
uy      EQU   $7B               ; 2
cnt2    EQU   $7D
vox     EQU   $7E
voy     EQU   $7F
vot     EQU   $80
vix     EQU   $81               ; 2
viy     EQU   $83               ; 2
vip     EQU   $85               ; 3
fB      EQU   $88               ; 分かれ道を描く間: スライス B、A、C の所（3 ずつ）
fA      EQU   $8B
fC      EQU   $90
fptr    EQU   $93               ; 線の表（3）
fcnt    EQU   $96
kxv     EQU   $97               ; 点の向き（-1、0、1）
kyv     EQU   $71
pdirty  EQU   $98               ; 送る計器の行（ビット 0〜3 左、4〜7 右）
lmask   EQU   $99
lrow    EQU   $9A
lcol    EQU   $9B
lcnt    EQU   $9C
ticks   EQU   $9D               ; このコマで過ぎたタイマの回数
t0      EQU   $9E               ; 2
ZERO    EQU   $A0               ; 32 バイトの 0（画面を消すのに写す）
TBUF    EQU   $60               ; 計器を描くときの作業用（トンネルの変数の所を使う）
PK_CYC  EQU   256               ; 曲の合間にキーを見るサイクル（sound.inc）
BGM_CYC EQU   350               ; 繰り返す曲で、戻ってから次に鳴らすまでのサイクル
