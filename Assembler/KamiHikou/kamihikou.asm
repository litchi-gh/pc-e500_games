; KAMIHIKOU（紙飛行機）: ワイヤーフレームのトンネルを飛ぶ疑似 3D ゲーム。4 ステージ
; 4 6 で左右、SPACE で上昇（離すと滑空で下がる）。左に出る矢印のとおりに分かれ道を曲がり、出口を目指す。
; 行き止まりはゲームオーバー、壁や板に当たるとダメージ。ON/BRK で BASIC へ戻る。
;
; ファイル:
;   kamihikou.asm  流れ、決まった数、変数（このファイル）
;   screens.inc    タイトル、難易度、ステージの紹介、クリア、ゲームオーバー、エンディング
;   fly.inc        飛ぶ処理: キー、動き、壁、分かれ道、物、案内、得点
;   view.inc       マップからトンネルのスライスを作り、四隅の線、枠、網目の点、穴を描く
;   objects.inc    行き止まり、出口、リング、アイテム、板、横風の筋、紙飛行機を描く
;   draw.inc       点、線、四角、かけ算
;   hud.inc        字、計器
;   lcd_fast.inc   仮想画面を LCD に送る
;   sound.inc      風の音、効果音、曲
;   make_data.py が作るもの: maps.inc（maps.txt から）、tables.inc、sprites.inc、text.inc、sound_data.inc、字
        ORG   $BA000            ; 置くアドレス。BFBFF までに収める（機械語エリア 5C00h バイト）
        INCLUDE "hardware.inc"

        INCLUDE "defs.inc"

start:  CALL  setup
title:  CALL  title_screen      ; SPACE で始める（ON/BRK なら C = 1）
        JPC   quit
        CALL  level_screen      ; 難易度を選ぶ
        JPC   quit
        CALL  new_game
stage_go:
        CALL  stage_intro
        CALL  fly_stage
        JPC   quit              ; ON/BRK
        MV    A,[fstate]
        CMP   A,FS_GOAL
        JRNZ  game_over
        CALL  stage_clear
        JPC   quit
        MV    A,[stage]
        INC   A
        MV    [stage],A
        CMP   A,STAGES
        JRC   stage_go
        CALL  ending
        JPC   quit
        JP    title
game_over:
        CALL  over_screen
        JPC   quit
        JP    title

quit:   CALL  snd_stop
        MV    A,[save_bp]
        MV    ($EC),A
        CALL  game_end
        RC
        RETF

        INCLUDE "main.inc"
        END
