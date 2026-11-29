; screens.inc: タイトル、ステージの紹介、クリア、ゲームオーバー、エンディング
; （kamihikou.asm から INCLUDE する）。ON/BRK が押されたら C = 1 で戻る

; ---- タイトル: ロゴと操作。しばらく待つと、自動で飛ぶ様子を見せる ----
title_screen:
        MV    A,SC_TITLE
        MV    [scene],A
        CMP   [autofly],0       ; テスト用に自動で飛ぶときは、すぐに始める
        JRZ   title_screen0
        RC
        RET
title_screen0:
        MV    A,0
        MV    [demo],A
        MV    X,title_pic       ; タイトルの絵（神飛行、副題、紙飛行機）を写す
        MV    Y,screen
        MV    (BP+cnt),30
title_screen1:
        MV    I,32
        MVL   (BP+TBUF),[X++]
        MV    I,32
        MVL   [Y++],(BP+TBUF)
        DEC   (BP+cnt)
        JRNZ  title_screen1
        CALL  show_all
        MV    BA,0
        MV    [tanim],BA
        MV    A,0
        MV    [tgk],A
        ; 左の「神飛行」は灰色のにじみを付けた 2 枚を交互に送り（ちらつきで灰色に見せる）、
        ; 右は紙飛行機と風の筋を動かす。PUSH SPACE は黒、灰色、消える、灰色、とゆっくり変わる。
        ; 1 回 約 18 ミリ秒。約 11 秒たつと自動で飛ぶ
        MV    A,$FF
        MV    [plane_dy],A
title1: CALL  send_gray         ; 灰色の 2 枚の間に、描くのと送るのを半分ずつ
        CALL  send_push
        CMP   [tgk],0
        JRNZ  title1a
        CALL  title_anim
        JR    title1b
title1a:
        CALL  send_right
title1b:
        CALL  pad_game
        TEST  (pad_now),PAD_BREAK
        JRNZ  title_brk
        TEST  (pad_new),PAD_A
        JRNZ  title_go
        MV    BA,[tanim]
        INC   BA
        MV    [tanim],BA
        MV    BA,[tanim]
        MV    I,TITLE_N
        SUB   BA,I
        JRC   title1
        ; 自動で飛ぶ
        MV    A,1
        MV    [demo],A
        MV    A,0
        MV    [demo_hit],A
        MV    [stage],A
        MV    A,250
        MV    [demo_t],A
        CALL  fly_stage
        JRC   title_brk
        MV    A,0
        MV    [demo],A
        MV    A,[demo_hit]
        CMP   A,0
        JRZ   title_screen
title_go:
        RC
        RET
title_brk:
        SC
        RET

; ---- 難易度を選ぶ: 4 6 で選び、SPACE で決める。ON/BRK なら C = 1 ----
; 難易度は前に選んだものが残る（始めは NORMAL）。違うのは飛ぶ速さだけ
level_screen:
        CMP   [autofly],0       ; テスト用に自動で飛ぶときは、そのまま
        JRZ   level_screen1
        RC
        RET
level_screen1:
        CALL  bgm_init          ; おとなしい曲を繰り返す
        CALL  clear_screen
        MV    (BP+trow),1
        MV    X,s_level
        CALL  deco_s
        MV    (BP+trow),3
        MV    X,s_lvhelp
        CALL  center_s
level_screen2:
        MV    (BP+trow),2       ; EASY NORMAL HARD（選んでいるものを白抜き）
        MV    (BP+cnt2),0
        MV    X,lv_tab
level_screen3:
        MV    A,[X++]
        MV    (BP+tx),A
        MV    (BP+tinv),0
        MV    A,[level]
        CMP   (BP+cnt2),A
        JRNZ  level_screen4
        MV    (BP+tinv),$FF
level_screen4:
        MV    Y,[X++]
        PUSHS X
        MV    X,Y
        CALL  str_s
        POPS  X
        INC   (BP+cnt2)
        CMP   (BP+cnt2),3
        JRNZ  level_screen3
        MV    (BP+tinv),0
        CALL  show_all
level_screen5:
        CALL  bgm_step          ; 曲を少し鳴らす（約 40 ミリ秒）
        CALL  pad_game
        TEST  (pad_now),PAD_BREAK
        JRNZ  title_brk
        TEST  (pad_new),PAD_A
        JRNZ  title_go
        MV    A,[level]
        TEST  (pad_new),PAD_LEFT
        JRZ   level_screen6
        CMP   A,0
        JRZ   level_screen5
        DEC   A
        JR    level_screen7
level_screen6:
        TEST  (pad_new),PAD_RIGHT
        JRZ   level_screen5
        CMP   A,2
        JRZ   level_screen5
        INC   A
level_screen7:
        MV    [level],A
        CALL  snd_sel           ; 切り替えた音
        JR    level_screen2
; 左の x と文字列（" EASY "、" NORMAL "、" HARD " を合わせて 144 ドット、真ん中にそろえる）
lv_tab: DB    48
        DP    s_easy
        DB    96
        DP    s_normal
        DB    156
        DP    s_hard

; ---- タイトルの左（x = 0〜95、4 行）に、灰色の 2 枚（title_g）を 1 枚ずつ交互に送る ----
send_gray:
        MV    X,title_g
        MV    A,[tgk]
        XOR   A,1
        MV    [tgk],A
        JRZ   send_gray0
        MV    BA,4*96
        ADD   X,BA
send_gray0:
        MV    (BP+lrow),0
send_gray1:
        MV    (BP+t0),0         ; x = 0〜63: 両端のコントローラ
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE
        CALL  set_b2
        MV    Y,LCD_B2+2
        MV    IL,64
        CALL  put_fwd
        MV    (BP+t0),0         ; x = 64〜95: 中央のコントローラ
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE
        CALL  set_a2
        MV    Y,LCD_A2+2
        MV    IL,32
        CALL  put_fwd
        INC   (BP+lrow)
        CMP   (BP+lrow),4
        JRNZ  send_gray1
        RET

; ---- タイトルの右（x = 112〜239、0〜2 行）を送る ----
send_right:
        MV    X,screen+112
        MV    (BP+lrow),0
send_right1:
        MV    (BP+t0),48        ; x = 112〜119: 中央の 48 桁から
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE
        CALL  set_a2
        MV    Y,LCD_A2+2
        MV    IL,8
        CALL  put_fwd
        MV    A,56              ; x = 175〜120: 中央の下半分（右から左）
        ADD   X,A
        MV    (BP+t0),0
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE+4
        CALL  set_a2
        MV    Y,LCD_A2+2
        MV    IL,56
        CALL  put_rev
        MV    A,120             ; x = 239〜176: 両端の下半分
        ADD   X,A
        MV    (BP+t0),0
        MV    A,(BP+lrow)
        ADD   A,LCD_PAGE+4
        CALL  set_b2
        MV    Y,LCD_B2+2
        MV    IL,64
        CALL  put_rev
        MV    A,176             ; 次の行の x = 112
        ADD   X,A
        INC   (BP+lrow)
        CMP   (BP+lrow),3       ; 3 行目は send_push が送る
        JRNZ  send_right1
        RET

; ---- タイトルの右の絵: 風の筋（紙飛行機の後ろを左へ流れる）と、上下にゆれる紙飛行機 ----
title_anim:
        MV    Y,screen+112      ; 風の所（0〜2 行の x = 112〜175）を消す
        MV    (BP+cnt),3
title_anim1:
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    A,176
        ADD   Y,A
        DEC   (BP+cnt)
        JRNZ  title_anim1
        MV    (BP+hdot),0
        MV    X,wind_tab        ; 風の筋: 紙飛行機の後ろから左へ流れる。x = 175 - (回数 × 速さ) mod 64
        MV    (BP+cnt2),4
title_anim2:
        MV    A,[X]
        MV    (BP+qy),A
        MV    A,[X+1]
        MV    (BP+mb),A
        MV    A,[X+2]
        MV    (BP+vt0),A
        PUSHS X
        MV    A,[tanim]
        MV    (BP+ma),A
        CALL  mul8
        AND   A,63
        MV    (BP+tq),A
        MV    A,175
        SUB   A,(BP+tq)
        MV    (BP+qx),A
        ADD   A,(BP+vt0)
        CMP   A,176
        JRC   title_anim4
        MV    A,175
title_anim4:
        MV    (BP+qx2),A
        CALL  hline
        POPS  X
        MV    A,3
        ADD   X,A
        DEC   (BP+cnt2)
        JRNZ  title_anim2
        MV    A,[tanim]         ; 紙飛行機の高さ: bob_tab[(回数 ÷ 8) mod 16]。変わったときだけ描き直す
        RC
        SHR   A
        RC
        SHR   A
        RC
        SHR   A
        AND   A,15
        MV    Y,bob_tab
        ADD   Y,A
        MV    A,[Y]
        MV    (BP+lcnt),A
        MV    A,[plane_dy]
        CMP   (BP+lcnt),A
        JRZ   title_anim9
        MV    A,(BP+lcnt)
        MV    [plane_dy],A
        MV    Y,screen+176      ; 紙飛行機の所（0〜2 行の x = 176〜239）を消す
        MV    (BP+cnt),3
title_anim3:
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    I,32
        MVL   [Y++],(ZERO)
        MV    A,176
        ADD   Y,A
        DEC   (BP+cnt)
        JRNZ  title_anim3
        MV    X,title_plane
        MV    Y,screen+184
        MV    (BP+cnt2),48
title_anim5:
        MV    A,[X++]           ; 1 桁 16 ドットを、ずらして 3 行に
        MV    (BP+tq),A
        MV    A,[X++]
        MV    (BP+tq+1),A
        MV    (BP+mt),0
        MV    A,(BP+lcnt)
        MV    (BP+mr),A
title_anim6:
        CMP   (BP+mr),0
        JRZ   title_anim7
        RC
        SHL   (BP+tq)
        SHL   (BP+tq+1)
        SHL   (BP+mt)
        DEC   (BP+mr)
        JR    title_anim6
title_anim7:
        MV    A,[Y]
        OR    A,(BP+tq)
        MV    [Y],A
        MV    A,[Y+240]
        OR    A,(BP+tq+1)
        MV    [Y+240],A
        PUSHS Y
        MV    BA,480
        ADD   Y,BA
        MV    A,[Y]
        OR    A,(BP+mt)
        MV    [Y],A
        POPS  Y
        INC   Y
        DEC   (BP+cnt2)
        JRNZ  title_anim5
title_anim9:
        RET

TITLE_N EQU   640               ; タイトルでこの回数だけ待つと、自動で飛ぶ
wind_tab: DB  5,3,10, 9,5,16, 13,2,8, 19,4,12      ; 風の筋: y、速さ、長さ
bob_tab: DB   2,2,3,3,4,5,5,6,6,6,5,5,4,3,3,2   ; 紙飛行機の上下（y）
tanim:  DW    0                 ; タイトルの回数
tgk:    DB    0                 ; いま送る灰色の絵（0、1）
plane_dy: DB  0                 ; 描いてある紙飛行機の高さ

; ---- PUSH SPACE（3 行目の x = 168〜239）: 回数で濃さを変え、毎回送る ----
; 128 回で 1 巡: 0〜63 黒、64〜79 灰色、80〜111 消える、112〜127 灰色。
; 灰色は、x + y + いまの灰色の絵の番号（tgk）が偶数の点だけ点ける（左の「神飛行」と同じ）
send_push:
        MV    A,[tanim]
        AND   A,127
        MV    (BP+tq+1),$FF     ; 黒
        CMP   A,64
        JRC   send_push2
        MV    (BP+tq+1),0       ; 消える
        CMP   A,80
        JRC   send_push1
        CMP   A,112
        JRC   send_push2
send_push1:
        MV    (BP+tq+1),1       ; 灰色
send_push2:
        MV    X,push_img
        MV    Y,screen+720+168
        MV    (BP+cnt),72
        MV    A,[tgk]           ; 灰色の形: (x + tgk) が偶数なら 55h、奇数なら AAh（x = 168 は偶数）
        MV    (BP+tq),$55
        CMP   A,0
        JRZ   send_push3
        MV    (BP+tq),$AA
send_push3:
        MV    A,[X++]
        CMP   (BP+tq+1),1
        JRNZ  send_push4
        AND   A,(BP+tq)
        JR    send_push5
send_push4:
        AND   A,(BP+tq+1)
send_push5:
        MV    [Y++],A
        XOR   (BP+tq),$FF
        DEC   (BP+cnt)
        JRNZ  send_push3
        MV    (BP+t0),0         ; x = 175〜168: 中央の下半分
        MV    A,LCD_PAGE+7
        CALL  set_a2
        MV    X,screen+720+176
        MV    Y,LCD_A2+2
        MV    IL,8
        CALL  put_rev
        MV    (BP+t0),0         ; x = 239〜176: 両端の下半分
        MV    A,LCD_PAGE+7
        CALL  set_b2
        MV    X,screen+720+240
        MV    Y,LCD_B2+2
        MV    IL,64
        JP    put_rev

; A × 16 ミリ秒待つ。キーを見て、SPACE（pad_new）か ON/BRK（C = 1）で戻る
wait_keys:
        MV    (BP+cnt2),A
wait_keys1:
        CALL  pad_game
        TEST  (pad_now),PAD_BREAK
        JRNZ  wait_keys8
        TEST  (pad_new),PAD_A
        JRNZ  wait_keys9
        MV    A,1
        CALL  game_wait
        DEC   (BP+cnt2)
        JRNZ  wait_keys1
wait_keys9:
        RC
        RET
wait_keys8:
        SC
        RET

; ---- ステージの紹介: STAGE n、名前、副題 ----
stage_intro:
        MV    A,SC_INTRO
        MV    [scene],A
        CALL  clear_screen
        MV    X,s_stage         ; "STAGE n" を nbuf に作る
        MV    Y,nbuf
stage_intro1:
        MV    A,[X++]
        CMP   A,0
        JRZ   stage_intro2
        MV    [Y++],A
        JR    stage_intro1
stage_intro2:
        MV    A,' '
        MV    [Y++],A
        MV    A,[stage]
        ADD   A,'1'
        MV    [Y++],A
        MV    A,0
        MV    [Y],A
        MV    (BP+trow),1
        MV    X,nbuf
        CALL  deco_s
        MV    A,[level]         ; 0 行目に難易度
        ADD   A,A
        ADD   A,A
        MV    X,lv_tab+1
        ADD   X,A
        MV    X,[X]
        MV    (BP+trow),0
        CALL  center_s
        CALL  stage_ptrs
        MV    (BP+trow),2
        MV    X,[st_name]
        CALL  center_s
        MV    (BP+trow),3
        MV    X,[st_sub]
        CALL  center_s
        CALL  show_all
        MV    X,m_open          ; オープニング（SPACE で止める）
        CALL  play_keys
        MV    A,30
        JP    game_wait

; st_name、st_sub をステージの表から
stage_ptrs:
        MV    A,[stage]         ; stage_tab + stage × 10
        ADD   A,A
        MV    (BP+tq),A
        ADD   A,A
        ADD   A,A
        ADD   A,(BP+tq)
        MV    X,stage_tab
        ADD   X,A
        MV    Y,[X+4]
        MV    [st_name],Y
        MV    Y,[X+7]
        MV    [st_sub],Y
        RET

; ---- ステージクリア: ダメージの少なさで点を足す（残り 1 につき 10 点） ----
stage_clear:
        MV    A,SC_CLEAR
        MV    [scene],A
        MV    A,DMAX
        MV    (BP+tq),A
        MV    A,[damage]
        MV    (BP+tq+1),A
        MV    A,(BP+tq)
        SUB   A,(BP+tq+1)
        MV    (BP+cnt2),A
        MV    X,nbuf+20         ; 足す点（BCD 5 バイト）を 0 から数える
        MV    I,5
        MVL   (BP+bcd_a),(ZERO)
stage_clear1:
        CMP   (BP+cnt2),0
        JRZ   stage_clear2
        MV    I,5
        MVL   (BP+bcd_b),(ZERO)
        MV    (BP+bcd_b+4),$10
        RC
        MV    I,5
        DADL  (BP+bcd_a+4),(BP+bcd_b+4)
        DEC   (BP+cnt2)
        JR    stage_clear1
stage_clear2:
        MV    I,5
        MVL   [bonus],(BP+bcd_a)
        MV    I,5                 ; 得点に足す
        MVL   (BP+bcd_b),(BP+bcd_a)
        MV    I,5
        MVL   (BP+bcd_a),[score]
        RC
        MV    I,5
        DADL  (BP+bcd_a+4),(BP+bcd_b+4)
        MV    I,5
        MVL   [score],(BP+bcd_a)
        CALL  clear_screen
        MV    (BP+trow),1
        MV    X,s_clear
        CALL  deco_s
        MV    (BP+trow),2
        MV    (BP+tx),40
        MV    X,s_bonus
        CALL  str_s
        MV    Y,bonus
        CALL  score_str_y
        CALL  str_8
        CALL  score_line
        CALL  show_all
        MV    X,m_clear         ; うれしい曲
        CALL  play_keys
        JPC   wait_keys8
        MV    A,160
        JP    wait_keys

; 3 行目に SCORE と得点
score_line:
        MV    (BP+trow),3
        MV    (BP+tx),40
        MV    X,s_score
        CALL  str_s
        CALL  score_str
; nbuf の 10 桁のうち、下の 8 桁を x = 148〜195 に（ゲーム中の欄と同じ 8 桁）
str_8:  INC   X
        INC   X
        MV    (BP+tx),148
        JP    str_s

; ---- ゲームオーバー ----
over_screen:
        MV    A,SC_OVER
        MV    [scene],A
        CALL  clear_screen
        MV    (BP+trow),1
        MV    X,s_over
        CALL  deco_s
        MV    (BP+trow),2
        MV    X,s_dead
        MV    A,[fstate]
        CMP   A,FS_DEAD
        JRZ   over_screen1
        MV    X,s_crash
over_screen1:
        CALL  center_s
        CALL  score_line
        CALL  show_all
        MV    X,m_over          ; 悲しい曲
        CALL  play_keys
        JPC   wait_keys8
        MV    A,160
        JP    wait_keys

; ---- エンディング ----
ending: MV    A,SC_END
        MV    [scene],A
        CALL  clear_screen
        MV    (BP+trow),0
        MV    X,s_congra
        CALL  center_s
        MV    (BP+trow),1
        MV    X,s_allclr
        CALL  deco_s
        MV    (BP+trow),2
        MV    X,s_thanks
        CALL  center_s
        CALL  score_line
        CALL  show_all
        MV    X,m_end
        CALL  play_keys
        JPC   wait_keys8
        MV    A,250
        JP    wait_keys

bonus:  DS    5
scene:  DB    0                 ; いまの画面（SC_*。テストで見る）
demo_hit: DB  0
