; sound.inc: 音（kamihikou.asm から INCLUDE する）
;
; 空を飛ぶ感じの、静かめの音にする。高い音はうるさいので、700 Hz までにしてある。
;   上昇（SPACE を押したとき）: 低い音から高い音へ、なめらかに上がる（glide、約 70 ミリ秒）
;   板、分かれ目の柱、行き止まりに当たったとき: 低く下がる音（glide、約 90 ミリ秒）
;   曲: ステージの始まり（オープニング）、クリア（うれしい曲）、ゲームオーバー（悲しい曲）、エンディング
; どれもブザー（SCR のビット 4）を自分の周期で反転して鳴らす。鳴らしている間は止まる。
; データは make_data.py が作る sound_data.inc。

; 16 ミリ秒のタイマが来ていたら数える。タイマの印は 1 回分しか残らないので、16 ミリ秒より
; 短い間隔で呼ぶ（スライス、線、LCD に送る行ごと）。A とフラグのほかは変えない。
tick_poll:
        TEST  (ISR),MTI
        JRZ   tick_poll1
        AND   (ISR),$FF-MTI
        INC   (BP+ticks)
tick_poll1:
        RET

; コマの初めから MINTICK 回たつまで待ち、たった回数を nt に入れる（6 回まで）。
frame_wait:
        CALL  tick_poll
        MV    A,(BP+ticks)
        CMP   A,MINTICK
        JRNC  frame_wait0
        MV    I,400
        WAIT
        JR    frame_wait
frame_wait0:
        MV    (BP+tq),A
        MV    (BP+tq+1),0       ; 速さを測る（タイマの回数の合計とコマの数）
        MV    I,(BP+tq)
        MV    BA,[tick_total]
        ADD   BA,I
        MV    [tick_total],BA
        MV    BA,[frames]
        INC   BA
        MV    [frames],BA
        MV    A,(BP+tq)
        CMP   A,7
        JRC   frame_wait1
        MV    A,6
frame_wait1:
        MV    [nt],A
        MV    (BP+ticks),0
        RET

; ---- なめらかに高さが変わる音: X = データ（DW 始めの半周期、終わりの半周期、1 周期ごとの差） ----
; 1 周期ごとに半周期を差の分だけ変え、終わりの半周期を越えたら止める。周期ごとに tick_poll を呼ぶ
glide:  MV    BA,[X]
        MV    (BP+snd_h),BA
        MV    BA,[X+2]
        MV    (BP+snd_n),BA
        MV    BA,[X+4]
        MV    (BP+tval),BA
        AND   (SCR),BZ_OFF
glide1: OR    (SCR),$10
        MV    I,(BP+snd_h)
        WAIT
        AND   (SCR),$8F
        MV    I,(BP+snd_h)
        WAIT
        CALL  tick_poll
        MV    BA,(BP+snd_h)
        MV    I,(BP+tval)
        ADD   BA,I
        MV    (BP+snd_h),BA
        TEST  (BP+tval+1),$80
        JRZ   glide2
        MV    I,(BP+snd_n)      ; 高くなる: 半周期が終わりより短くなったら止める
        SUB   BA,I
        JRNC  glide1
        RET
glide2: MV    (BP+tq),BA        ; 低くなる: 半周期が終わりより長くなったら止める
        MV    BA,(BP+snd_n)
        MV    I,(BP+tq)
        SUB   BA,I
        JRNC  glide1
        RET

; ---- 上昇の音（SPACE を押している間、1 コマに 1 回）: 「ぷぁー」と上がっていく ----
; 半周期 hold_h の音を、hold_b（半周期と同じ単位）の長さだけ鳴らす。1 周期ごとに HOLD_D ずつ高くし、
; HOLD_END（約 620 Hz）で止める。次のコマはその高さから続ける。周期ごとに tick_poll を呼ぶ
HOLD_H0 EQU   1460              ; 押し始めの高さ（約 260 Hz）
HOLD_END EQU  602               ; いちばん高い所（約 620 Hz）
HOLD_D  EQU   14                ; 1 周期ごとに高くする量
HOLD_BUD0 EQU 30720             ; 押し始めのコマに鳴らす長さ（約 40 ミリ秒）
HOLD_BUD EQU  10752             ; 押している間、1 コマに鳴らす長さ（約 14 ミリ秒）
snd_hold:
        CMP   [demo],0          ; デモ（タイトルの後ろで自動で飛ぶ）では鳴らさない
        JRNZ  snd_hold8
        MV    BA,[hold_h]
        MV    (BP+snd_h),BA
        MV    BA,[hold_b]
        MV    (BP+snd_n),BA
        AND   (SCR),BZ_OFF
snd_hold1:
        OR    (SCR),$10
        MV    I,(BP+snd_h)
        WAIT
        AND   (SCR),$8F
        MV    I,(BP+snd_h)
        WAIT
        CALL  tick_poll
        MV    BA,(BP+snd_h)     ; 残り -= 半周期 × 2 + 34
        ADD   BA,BA
        MV    I,BA
        MV    BA,(BP+snd_n)
        SUB   BA,I
        JRC   snd_hold9
        MV    I,34
        SUB   BA,I
        JRC   snd_hold9
        MV    (BP+snd_n),BA
        MV    BA,(BP+snd_h)     ; 高くする（HOLD_END まで）
        MV    I,HOLD_D
        SUB   BA,I
        MV    (BP+tq),BA
        MV    I,HOLD_END
        SUB   BA,I
        MV    BA,(BP+tq)
        JRNC  snd_hold2
        MV    BA,HOLD_END
snd_hold2:
        MV    (BP+snd_h),BA
        JR    snd_hold1
snd_hold9:
        MV    BA,(BP+snd_h)
        MV    [hold_h],BA
        RET
snd_hold8:
        RET

; 矢印が出たときの警告の音「ピポッ」（約 520 Hz、約 690 Hz を 30 ミリ秒ずつ）
snd_warn:
        CMP   [demo],0          ; デモでは鳴らさない
        JRNZ  snd_hold8
        MV    X,g_wa
        CALL  glide
        MV    X,g_wb
        JP    glide

; 当たった音
snd_hit:
        CMP   [demo],0          ; デモでは鳴らさない
        JRNZ  snd_hold8
        MV    X,g_hit
        JR    glide

; 墜落して紙飛行機がくしゃくしゃになる: 形（A = 5〜10）ごとに、しおしおと下がっていく音を 1 つ
snd_wilt:
        CMP   [demo],0          ; デモでは鳴らさない
        JRNZ  snd_hold8
        SUB   A,5
        MV    (BP+tq),A         ; × 6（1 つ 6 バイト）
        ADD   A,A
        ADD   A,(BP+tq)
        ADD   A,A
        MV    X,wilt_tab
        ADD   X,A
        JP    glide

; 難易度を切り替えた音
snd_sel:
        MV    X,g_sel
        JP    glide

; ---- 繰り返す曲（難易度の画面）: bgm_step を呼ぶたびに、約 40 ミリ秒ずつ鳴らす ----
; 鳴らしている間は止まるので、少しずつ鳴らして、その合間にキーを見る。曲の形は play_keys と同じ
BGM_C   EQU   BGM_CYC           ; 戻ってから次に鳴らすまでのサイクル（録音して周期がそろうように合わせた）
bgm_init:
        MV    X,m_level
        MV    [bgm_p],X
        MV    BA,0
        MV    [bgm_n],BA
        MV    [bgm_w],BA
        RET
bgm_step:
        MV    BA,[bgm_n]        ; 今の音の残り（周期の数か、休符の 16 ミリ秒の回数）
        MV    (BP+tq),BA
        MV    A,(BP+tq)
        OR    A,(BP+tq+1)
        JRNZ  bgm_step2
        MV    X,[bgm_p]         ; 次の音
        MV    BA,[X]
        INC   BA
        JRNZ  bgm_step1
        MV    X,m_level         ; 終わり: 初めから
bgm_step1:
        MV    BA,[X++]
        MV    [bgm_h],BA
        MV    BA,[X++]
        MV    [bgm_n],BA
        MV    [bgm_p],X
        MV    BA,0              ; 新しい音は止めた半周期なしで始める
        MV    [bgm_w],BA
bgm_step2:
        MV    BA,[bgm_h]
        MV    (BP+snd_h),BA
        MV    A,(BP+snd_h)
        OR    A,(BP+snd_h+1)
        JRNZ  bgm_step4
        MV    BA,[bgm_n]        ; 休符: 16 ミリ秒を 2 回まで待つ（A は BA の下なので、しまってから入れる）
        DEC   BA
        JRZ   bgm_step3
        DEC   BA
        MV    [bgm_n],BA
        MV    A,2
        JP    game_wait
bgm_step3:
        MV    [bgm_n],BA
        MV    A,1
        JP    game_wait
bgm_step4:
        MV    BA,[bgm_n]
        MV    (BP+snd_n),BA
        MV    BA,[bgm_w]        ; 前の回に止めた半周期の残り（呼んだ側がキーを見た時間を引いたもの）
        MV    (BP+tq),BA
        MV    A,(BP+tq)
        OR    A,(BP+tq+1)
        JRZ   bgm_step5
        MV    I,BA
        WAIT
bgm_step5:
        OR    (SCR),$10
        MV    I,(BP+snd_h)
        WAIT
        AND   (SCR),$8F
        MV    BA,(BP+snd_n)
        DEC   BA
        MV    (BP+snd_n),BA
        JRZ   bgm_step6         ; 音の終わり（後は休符）
        TEST  A,$0F
        JRZ   bgm_step7         ; 16 周期ごとに戻ってキーを見てもらう
        MV    I,(BP+snd_h)
        WAIT
        JR    bgm_step5
bgm_step7:                      ; 止めている半周期の残り = 半周期 - 戻ってから次に鳴らすまでのサイクル
        MV    BA,(BP+snd_h)
        MV    I,BGM_C
        SUB   BA,I
        JRNC  bgm_step8
bgm_step6:
        MV    BA,0
bgm_step8:
        MV    [bgm_w],BA
        MV    BA,(BP+snd_n)
        MV    [bgm_n],BA
        RET

; 音を止める
snd_stop:
        JP    sound_off

PK_C    EQU   PK_CYC            ; キーを見るのにかかるサイクル（録音して周期がそろうように合わせた）
; ---- 曲: X = 曲。1 音ごと（長い音は 32 周期ごと）にキーを見て、SPACE で止める。ON/BRK なら C = 1 ----
; 1 音 = DW 半周期のサイクル数, DW 周期の数。休符は DW 0, 16 ミリ秒の回数。$FFFF で終わり
play_keys:
        AND   (SCR),BZ_OFF
play_keys1:
        PUSHS X
        CALL  pad_game
        POPS  X
        TEST  (pad_now),PAD_BREAK
        JRNZ  play_keys8
        TEST  (pad_new),PAD_A
        JRNZ  play_keys9
        MV    BA,[X++]
        MV    (BP+snd_h),BA
        MV    BA,[X++]
        MV    (BP+snd_n),BA
        MV    BA,(BP+snd_h)
        INC   BA
        JRZ   play_keys9
        MV    A,(BP+snd_h)
        OR    A,(BP+snd_h+1)
        JRNZ  play_keys2
        MV    A,(BP+snd_n)      ; 休符
        PUSHS X
        CALL  game_wait
        POPS  X
        JR    play_keys1
play_keys2:
        OR    (SCR),$10
        MV    I,(BP+snd_h)
        WAIT
        AND   (SCR),$8F
        MV    BA,(BP+snd_n)
        DEC   BA
        MV    (BP+snd_n),BA
        JRZ   play_keys4        ; 音の終わり
        TEST  A,$1F
        JRZ   play_keys3
        MV    I,(BP+snd_h)
        WAIT
        JR    play_keys2
play_keys3:                     ; 32 周期ごとにキーを見る。見た時間は、この半周期の待ちから引く
        PUSHS X                 ; （引かないと、その周期だけ長くなり、音がごろつく）
        CALL  pad_game
        POPS  X
        TEST  (pad_now),PAD_BREAK
        JRNZ  play_keys8
        TEST  (pad_new),PAD_A
        JRNZ  play_keys9
        MV    BA,(BP+snd_h)
        MV    I,PK_C
        SUB   BA,I
        JRC   play_keys2
        JRZ   play_keys2
        MV    I,BA
        WAIT
        JR    play_keys2
play_keys4:
        MV    I,(BP+snd_h)
        WAIT
        JR    play_keys1
play_keys9:
        AND   (SCR),BZ_OFF
        RC
        RET
play_keys8:
        AND   (SCR),BZ_OFF
        SC
        RET
