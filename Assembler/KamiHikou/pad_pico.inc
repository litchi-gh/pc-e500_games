; pad_pico.inc: pad.inc の pad_read に、PokePicoI/F のコントローラのボタンを足す
; （hardware.inc と pad.inc の後に INCLUDE する。pico.inc を読み込む）
;
;           CALL  game_start
;           CALL  pico_init         ; PokePicoI/F に 1 回聞く。答えがなければ以後は聞かない
;   loop:   CALL  pico_read         ; pad_read の代わり。A = (pad_now)
;
; 本体のキーと OR でまとめるので、本体のキーでも遊べる。ボタンの割り当ては pico.inc。

        INCLUDE "pico.inc"

; pad_read で本体のキーを読み、コントローラのボタンを足す。A = (pad_now)
pico_read:
        CALL  pad_read
        CALL  pico_pad
        OR    (pad_now),A
        MV    A,(pad_old)       ; 新しく押されたもの = 今 かつ 前でない
        XOR   A,$FF
        AND   A,(pad_now)
        MV    (pad_new),A
        MV    A,(pad_now)
        RET
