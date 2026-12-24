# PC-E500 ゲーム集

SHARP PC-E500 シリーズ（PC-E500、PC-E500S、PC-E650 など）で動くゲームを集めました。機械語のゲームと BASIC のゲームがあります。どれも [PC-E500 開発ツール](https://github.com/litchi-gh/pc-e500_tools)で作り、そのエミュレータで確かめています。

シャープとは関係のない、個人のプロジェクトです。

## 機械語

| 画面 | ゲーム | 内容 |
|---|---|---|
| <img src="Assembler/PokeRacer/screens/seaside.png" alt="ポケレーサー" width="480"> | [ポケレーサー](Assembler/PokeRacer/README.md) | 後ろから見た道を走るレース<br>車 3 台、8 ステージ、アイテム<br>コースの図 |
| <img src="Assembler/KamiHikou/screens/flight.png" alt="神飛行" width="480"> | [神飛行 - KAMIHIKOU -](Assembler/KamiHikou/README.md) | ワイヤーフレームのトンネルを紙飛行機で飛ぶ疑似 3D<br>4 ステージ、Y 字の分かれ道、リング、横風<br>難易度 3 段階 |
| <img src="images/ninebox.png" alt="ナインボックス" width="480"> | [ナインボックス](Assembler/NineBox/README.md) | 3 × 3 のマスを埋めて消すパズル |
| <img src="images/starcatch.png" alt="スターキャッチ" width="480"> | [スターキャッチ](Assembler/StarCatch/README.md) | 敵をよけて星を取る |
| <img src="images/meteor.png" alt="メテオ" width="480"> | [メテオ](Assembler/Meteor/README.md) | 飛んでくる隕石を撃つ |

## BASIC

| 画面 | ゲーム | 内容 |
|---|---|---|
| <img src="BASIC/LuminaSaga/screens/battle.png" alt="LUMINA SAGA" width="480"> | [LUMINA SAGA](BASIC/LuminaSaga/README.md) | BASIC だけで作った RPG<br>68 画面の世界、仲間 3 人、ボス 7 体、記録<br>RAM 64 KB 以上 |
| <img src="images/starrun.png" alt="スターランナー" width="480"> | [スターランナー](BASIC/StarRunner/README.md) | 流れてくる隕石をよけながら進む |
| <img src="images/highlow.png" alt="数当て" width="480"> | [数当て](BASIC/HighLow/README.md) | 1〜100 の数を当てる |
| <img src="images/reflex.png" alt="反応速度" width="480"> | [反応速度](BASIC/Reflex/README.md) | 音が鳴ったら、すぐに SPACE を押す |

## 遊び方

| したいこと | 方法 |
|---|---|
| エミュレータで遊ぶ | VS Code に拡張機能「PC-E500 開発ツール」を入れ、このフォルダを開き、`.asm` か `.BAS` を開いて `F5` |
| 実機で遊ぶ | 機械語のゲームは BIN を、BASIC のゲームは `.BAS` を送る（[実機へ送る](https://github.com/litchi-gh/pc-e500_tools/blob/main/docs/manual/14_TRANSFER.md)）。ポケレーサー、神飛行、ナインボックスは BIN 付き。スターキャッチとメテオは `e500 bin 名前.asm`（VS Code では「PC-E500: BIN を作成」）で作る。機械語エリアを確保する行、`LOAD M`、`CALL` の行は `e500 bin` が表示する |
| テストを流す | コマンド `e500` で `e500 test .`（機械語のゲームにテストが付いています） |

`.asm` が使う INCLUDE ファイル（`game.inc`、`screen.inc` など）は、拡張機能とコマンド `e500` に入っています。拡張機能の入れ方は [pc-e500_tools のインストール](https://github.com/litchi-gh/pc-e500_tools/blob/main/docs/manual/02_INSTALL.md)にあります。

## ライセンス

[MIT](LICENSE)
