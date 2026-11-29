; lcd_fast.inc: 仮想画面を LCD に速く送る（kamihikou.asm から INCLUDE する）
;
; ポケレーサーの送り方と同じ。毎コマ送るのはトンネルの所（x = VL〜VR、576 バイト）だけで、
; 計器は変わった行だけ送る（pdirty のビット 0〜3 が左の行、4〜7 が右の行）。
;
; データは 14 サイクル以上の間をあけて書く（実機の LCD は、それより速いと取りこぼす）。
; LCD のアドレスは 0A00xh 台（ROM と同じ。2000h 台の遅い窓を通らない）。
;
; LCD の並び: 両端のコントローラ（B）の 0〜3 ページは x = 0〜63、4〜7 ページは x = 239〜176（右から左）。
; 中央のコントローラ（A）の 0〜3 ページは x = 64〜119、4〜7 ページは x = 175〜120（右から左）。

LCD_A2  EQU   $A008             ; 中央のコントローラ: 命令、+1 状態、+2 データ
LCD_B2  EQU   $A004             ; 両端のコントローラ

; トンネルの所と、変わった計器の行を送る。1 行を 4 つに分ける:
;   両端の上半分（x = 0〜63）: 左の計器の行が変わっていれば 0 から、でなければ VL から
;   中央の上半分（x = 64〜119）、中央の下半分（x = 175〜120）: いつも
;   両端の下半分（x = 239〜176）: 右の計器の行が変わっていれば全部、でなければ VR〜176 だけ
show:   MV    A,(BP+pdirty)
        MV    (BP+lmask),A
        MV    (BP+pdirty),0
        MV    X,screen
        MV    (BP+vp),X         ; 行の先頭
        MV    (BP+lrow),0
show1:  CALL  tick_poll
        MV    (BP+lcol),VL
        MV    IL,64-VL
        TEST  (BP+lmask),1
        JRZ   show2
        MV    (BP+lcol),0
        MV    IL,64
show2:  MV    (BP+lcnt),IL
        MV    A,(BP+lcol)
        MV    (BP+t0),A
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE
        CALL  set_b2
        MV    X,(BP+vp)
        MV    A,(BP+lcol)
        ADD   X,A
        MV    IL,(BP+lcnt)
        MV    Y,LCD_B2+2
        CALL  put_fwd
        MV    (BP+t0),0         ; x = 64〜119: 中央の 0 桁から
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE
        CALL  set_a2
        MV    X,(BP+vp)
        MV    A,64
        ADD   X,A
        MV    Y,LCD_A2+2
        MV    IL,56
        CALL  put_fwd
        MV    A,(BP+lrow)       ; x = 175〜120: 中央の下半分（右から左）
        ADD   A,LCD_PAGE+4
        CALL  set_a2
        MV    X,(BP+vp)
        MV    A,176
        ADD   X,A
        MV    Y,LCD_A2+2
        MV    IL,56
        CALL  put_rev
        MV    (BP+t0),239-VR    ; x = VR〜176（右の計器が変わっていれば 239〜176）
        MV    A,VR+1
        MV    IL,VR-175
        TEST  (BP+lmask),$10
        JRZ   show3
        MV    (BP+t0),0
        MV    A,240
        MV    IL,64
show3:  MV    (BP+lcnt),IL
        MV    X,(BP+vp)
        ADD   X,A
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE+4
        CALL  set_b2
        MV    IL,(BP+lcnt)
        MV    Y,LCD_B2+2
        CALL  put_rev
        MV    X,(BP+vp)         ; 次の行
        MV    A,240
        ADD   X,A
        MV    (BP+vp),X
        RC
        SHR   (BP+lmask)
        INC   (BP+lrow)
        CMP   (BP+lrow),4
        JRNZ  show1
        RET

; 画面の上の記号（インジケータ）を決まった形にする: RUN と BUSY を点け、ほかは消す（BATT だけは
; ROM の作業域 BFC97h のビット 0 のまま）。記号は中央のコントローラの 63 桁、ページ 0、4、5、6 にある
; （解析 4 章 §4.7）。割り込みを止めている間は ROM が書き換えないので、始めに 1 回書く
IND_BUSY EQU  $01               ; ページ 0 のビット 0
IND_RUN EQU   $02               ; ページ 0 のビット 1
set_indicators:
        MV    (BP+t0),63
        MV    A,LCD_PAGE
        CALL  set_a2
        MV    A,IND_RUN+IND_BUSY
        MV    [LCD_A2+2],A
        MV    A,LCD_PAGE+4
        CALL  set_a2
        MV    A,0
        MV    [LCD_A2+2],A
        MV    A,LCD_PAGE+5
        CALL  set_a2
        MV    A,0
        MV    [LCD_A2+2],A
        MV    A,LCD_PAGE+6
        CALL  set_a2
        MV    A,[$BFC97]        ; BATT（電池が少ない）は ROM のまま
        AND   A,1
        MV    [LCD_A2+2],A
        RET

; 画面全体を送る（メニューの画面）
show_all:
        MV    (BP+pdirty),$FF
        JR    show

; コントローラのページ A、桁 (t0) にする（BUSY を待つ）
set_a2: MV    Y,LCD_A2
        JR    set_ab2
set_b2: MV    Y,LCD_B2
set_ab2:
        MV    (BP+t0+1),A
set_ab2a:
        MV    A,[Y+1]
        TEST  A,LCD_BUSY
        JRNZ  set_ab2a
        MV    A,(BP+t0+1)
        MV    [Y],A
set_ab2b:
        MV    A,[Y+1]
        TEST  A,LCD_BUSY
        JRNZ  set_ab2b
        MV    A,(BP+t0)
        ADD   A,LCD_COLUMN
        MV    [Y],A
set_ab2c:
        MV    A,[Y+1]
        TEST  A,LCD_BUSY
        JRNZ  set_ab2c
        RET

; [X++] から [Y] へ IL バイト。書く間隔は 14 サイクル
put_fwd:
        MV    A,[X++]
        MV    [Y],A
        DEC   IL
        JRNZ  put_fwd
        RET

; [--X] から [Y] へ IL バイト。書く間隔は 15 サイクル
put_rev:
        MV    A,[--X]
        MV    [Y],A
        DEC   IL
        JRNZ  put_rev
        RET
