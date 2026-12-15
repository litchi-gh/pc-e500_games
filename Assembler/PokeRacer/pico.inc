; pico.inc: PokePicoI/F につないだコントローラのボタンを読む（ほかの INCLUDE は要らない）
;
;           CALL  pico_init         ; 始めに 1 回。PokePicoI/F に聞き、答えがなければ以後は聞かない
;   loop:   CALL  pico_pad          ; A = 押しているボタン（PICO_LEFT など。pad.inc の PAD_ と同じビット）
;
; 11 ピンで、XOUT を Low のまま BUSY を High にし、データ線に 0101、1010、0000 を
; 順に出してから BUSY を Low にする（PokePicoI/F の決まった聞き方）。ボタンの状態を
; 4 バイトで受け取る。デバイスコードを送らないので、ブザーは鳴らない。割り込みを
; 止めたままでよい。PokePicoI/F は、キー入力が有効で CE-140F モードのときだけ答える。
; つないでいない、または答えないときは、約 25 ms 待って諦め、以後は A = 0 をすぐ返す。
; 途中で抜いたときも、1 回諦めたら以後は聞かない。1 回聞くのに 1 ms ほどかかる。
;
; ボタン（Xbox の位置。PlayStation は × = A、○ = B、□ = X、△ = Y）:
;   十字キー、左スティック → 上下左右   A → PICO_A   B → PICO_B   X、Y → PICO_C
;   Xbox（PS）ボタン、ON/BRK に割り当てたキー → PICO_BREAK
;
; XOUT はブザーと同じ線なので、鳴っている音は聞いている間だけ止める。終われば戻す。
; 内部 RAM は使わない（A、I、X を使う）。

PICO_LEFT       EQU $01
PICO_RIGHT      EQU $02
PICO_UP         EQU $04
PICO_DOWN       EQU $08
PICO_A          EQU $10
PICO_B          EQU $20
PICO_C          EQU $40
PICO_BREAK      EQU $80

PICO_EOL        EQU $F3         ; E ポートの出力（BUSY はビット 6）
PICO_EOH        EQU $F4         ; E ポートの出力（DOUT はビット 2）
PICO_EIL        EQU $F5         ; E ポートの入力（ACK はビット 7）
PICO_EIH        EQU $F6         ; E ポートの入力（返事は上位 4 ビット）
PICO_SCR        EQU $FD         ; システム制御（XOUT とブザーはビット 4〜6）

PICO_ASK1       EQU $05         ; 聞くときにデータ線に出す並び
PICO_ASK2       EQU $0A
PICO_MARK       EQU $A0         ; 返事の 1 バイト目の上位 4 ビット
PICO_HOLD       EQU 80          ; 1 つの並びを出しておく長さ（WAIT、約 0.1 ms）
PICO_WAITN      EQU $0600       ; ACK を待つ回数（約 25 ms）

pico_on:        DB  0           ; 1: PokePicoI/F が答えている
pico_ans:       DS  4,0         ; 返事: 状態、ボタン 0〜7、8〜15、16〜23
pico_was:       DB  0           ; 聞く前の SCR（音）
pico_cnt:       DB  0
pico_val:       DB  0
pico_bits:      DB  0           ; この前に読んだボタン

; 1 回聞いて、答えたかどうかを覚える。
pico_init:
        CALL  pico_ask
        MV    A,0
        JRC   pico_init1
        MV    A,1
pico_init1:
        MV    [pico_on],A
        RET

; A = 押しているボタン（PICO_ のビット）。答えないときは 0
pico_pad:
        MV    A,[pico_on]
        CMP   A,0
        JRZ   pico_pad0
        CALL  pico_ask
        JRNC  pico_pad1
        MV    A,0               ; 答えなくなった（抜いた）
        MV    [pico_on],A
pico_pad0:
        MV    [pico_bits],A
        RET
pico_pad1:
        MV    A,0
        TEST  [pico_ans+1],$01  ; 上
        JRZ   pico_pad2
        OR    A,PICO_UP
pico_pad2:
        TEST  [pico_ans+1],$02  ; 下
        JRZ   pico_pad3
        OR    A,PICO_DOWN
pico_pad3:
        TEST  [pico_ans+1],$04  ; 左
        JRZ   pico_pad4
        OR    A,PICO_LEFT
pico_pad4:
        TEST  [pico_ans+1],$08  ; 右
        JRZ   pico_pad5
        OR    A,PICO_RIGHT
pico_pad5:
        TEST  [pico_ans+1],$10  ; A
        JRZ   pico_pad6
        OR    A,PICO_A
pico_pad6:
        TEST  [pico_ans+1],$20  ; B
        JRZ   pico_pad7
        OR    A,PICO_B
pico_pad7:
        TEST  [pico_ans+1],$C0  ; X、Y
        JRZ   pico_pad8
        OR    A,PICO_C
pico_pad8:
        TEST  [pico_ans+2],$40  ; Xbox（PS）ボタン
        JRNZ  pico_pad_brk
        TEST  [pico_ans],$02    ; ON/BRK に割り当てたキーを押している
        JRZ   pico_pad10
pico_pad_brk:
        OR    A,PICO_BREAK
pico_pad10:
        MV    [pico_bits],A
        RET

; 黙って聞き、返事 4 バイトを pico_ans に受ける。C = 1: 答えがない
pico_ask:
        MV    A,(PICO_SCR)
        MV    [pico_was],A
        AND   (PICO_SCR),$8F    ; XOUT を Low（鳴っている音を止める）
        MV    A,(PICO_EOH)
        AND   A,$F0
        OR    A,PICO_ASK1
        MV    (PICO_EOH),A      ; データ線に 0101
        OR    (PICO_EOL),$40    ; BUSY を High
        MV    I,PICO_HOLD
        WAIT
        MV    A,(PICO_EOH)
        AND   A,$F0
        OR    A,PICO_ASK2
        MV    (PICO_EOH),A      ; 1010（4 本を 1 回で変える）
        MV    I,PICO_HOLD
        WAIT
        AND   (PICO_EOH),$F0    ; データ線を返事のために放す
        MV    I,PICO_HOLD
        WAIT
        AND   (PICO_EOL),$BF    ; BUSY を Low: 聞き終わり
        MV    X,pico_ans
        MV    A,4
        MV    [pico_cnt],A
pico_ask4:
        CALL  pico_nibble       ; 1 バイトを 4 ビットずつ、下位から
        JRC   pico_fail
        MV    [pico_val],A
        CALL  pico_nibble
        JRC   pico_fail
        SWAP  A
        MV    IL,[pico_val]
        ADD   A,IL
        MV    [X++],A
        MV    A,[pico_cnt]
        DEC   A
        MV    [pico_cnt],A
        JRNZ  pico_ask4
        CALL  pico_sound
        MV    A,[pico_ans]
        AND   A,$F0
        CMP   A,PICO_MARK       ; PokePicoI/F の返事か
        JRNZ  pico_fail1
        RC
        RET
pico_fail:
        AND   (PICO_EOL),$BF
        AND   (PICO_EOH),$F0
        CALL  pico_sound
pico_fail1:
        SC
        RET

; 音を聞く前の設定に戻す
pico_sound:
        AND   (PICO_SCR),$8F
        MV    A,[pico_was]
        AND   A,$70
        OR    (PICO_SCR),A
        RET

; A = 4 ビット。C = 1: 時間切れ
pico_nibble:
        CALL  pico_high
        JRC   pico_nibble1
        MV    A,(PICO_EIH)
        SWAP  A
        AND   A,$0F
        OR    (PICO_EOL),$40    ; BUSY: 受け取った
        PUSHU A
        CALL  pico_low
        POPU  A
        AND   (PICO_EOL),$BF
pico_nibble1:
        RET

; ACK が High になるのを待つ。C = 1: 時間切れ
pico_high:
        MV    I,PICO_WAITN
pico_high1:
        TEST  (PICO_EIL),$80
        JRNZ  pico_ok
        DEC   I
        JRNZ  pico_high1
        SC
        RET
pico_ok:
        RC
        RET

; ACK が Low になるのを待つ。C = 1: 時間切れ
pico_low:
        MV    I,PICO_WAITN
pico_low1:
        TEST  (PICO_EIL),$80
        JRZ   pico_ok
        DEC   I
        JRNZ  pico_low1
        SC
        RET
