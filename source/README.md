# INDIANA SHONES C移植

MSX BASIC版 INDIANA SHONES を z88dk の C に書き換えたもの (2026-12-17完成)。
この `source/` ディレクトリがC版で、元のBASIC版は [`old/`](old/) に保存してある
(`shones1.bas` / `shones1.asm` / `autoexec.bas`。`program.bin` は `old/` か
このディレクトリ直下のどちらにあっても Makefile が見つける)。
PLAY文の曲は MMLコンバータで変換し、aburi6800 の
[msx-PSGSoundDriver](https://github.com/aburi6800/msx-PSGSoundDriver) で鳴らす。

## 音楽データ

| データ | 元の行 | 長さ |
|---|---|---|
| `src/music_main_theme.asm` | 8510-8540 MAIN THEME | 393フレーム / 6.55秒 |
| `src/music_miss.asm` | 8610-8630 MISS (2ch) | 121フレーム / 2.02秒 |
| `src/music_game_over.asm` | 8710-8730 GAME OVER | 360フレーム / 6.00秒 |
| `src/music_round_start.asm` | 8760-8780 ROUND START | 206フレーム / 3.43秒 |
| `src/music_round_clear.asm` | 8810-8830 ROUND CLEAR | 327フレーム / 5.45秒 |
| `src/music_all_clear.asm` | 8910-8940 ALL CLEAR | 880フレーム / 14.67秒 |
| `src/sfx_item.asm` | 850行 アイテム取得SE (優先度10) | 7フレーム / 0.12秒 |

全曲ともトラック間のフレーム数が一致している (同期ずれなし)。
MISS の `S0M1000` エンベロープは、1フレーム刻みの音量減衰で近似した。

ドア移動音 (6200行、SOUND文) は `src/door_se.asm` でPSGレジスタ直書き
として移植済み。チャンネルCのトーン周期3614〜3834 (約30Hz) はドライバの
ノート範囲外のため。ドライバの割り込みがミキサを書き換えてしまうので、
再生前にドライバを停止する (ゲーム中はBGMが鳴っておらず、次の曲/SE再生で
ドライバは再開する)。音量値16〜18 (エンベロープモードのビット) も
BASIC版そのまま書き込む。

## 構成

- `tools/mml2psgdrv.py` — MSX BASIC の PLAY MML を PSGSoundDriver の
  トラックデータ (asm) に変換する。`.bas` の行範囲から PLAY文を抽出できる。
  対応: `T/L/O/V`、音符 (#/+/-)、休符、付点、`<` `>`、`S/M` (減衰近似)。
  音長は60fpsフレームに有理数で換算し、累積丸めでトラックの同期を保つ。
- `src/sound_shim.asm` — ドライバ (アンダースコア無しシンボル) を
  C から呼ぶためのシム。通常ラベル+接頭辞の流儀。
  曲の終了判定 `sounddrv_bgm_playing()` / `sounddrv_sfx_playing()` もここ:
  トラックワークの先頭アドレスがゼロ化されることを見て判定している。
  (当初ドライバの `SOUNDDRV_STATE` 再生ビットが曲終了時にクリアされなかった
  ための回避策だったが、ドライバ側は 88ed399 で修正済み。シム側の判定は
  そのまま残しても害はない)
- `src/main.c` — デモ本体。全曲+アイテムSE+ドア音を順に再生する
  (`make demo.rom`、16KB)。

## ビルド

z88dk と、別リポジトリのPSGサウンドドライバ
[msx-PSGSoundDriver](https://github.com/aburi6800/msx-PSGSoundDriver) が必要。
ドライバはこのリポジトリと並べてクローンしておく
(`../../msx-PSGSoundDriver/src/msx/psgdriver.asm` を参照する。
別の場所にある場合は `make DRIVER=/path/to/psgdriver.asm`)。

```
export PATH=/path/to/z88dk/bin:$PATH
export ZCCCFG=/path/to/z88dk/lib/config
make            # game.rom (32KB) と demo.rom (16KB)
make game.rom   # ゲーム本体のみ
make test       # コンバータの単体テスト
```

音楽データ (`src/music_*.asm` / `src/sfx_item.asm`) は `old/shones1.bas` から、
キャラクタ/カラー/スプライトデータ (`src/data/*.bin`) は `program.bin` から、
必要に応じて自動で再生成される。

## 検証 (2026-12-17)

- 単体テスト7件通過。
- openMSX (C-BIOS MSX1) で demo.rom を実行し全曲録音。各曲の実測長が
  変換値と一致 (末尾の全休符分を除く): MAIN THEME 6.59秒、
  GAME OVER 6.02秒、ROUND START 3.45秒、ROUND CLEAR 3.29秒 (休符2.18秒除く)、
  ALL CLEAR 12.03秒 (休符2.67秒除く)、アイテムSE 0.13秒。
- 実機未検証。

## ゲーム本体 (2026-12-17)

`make game.rom` でゲーム本体がビルドできる (32KB ROMにパディング)。
BASIC版の状態遷移 (310行 ON GS GOSUB) に合わせた構造:

- `src/game.c` — 状態機械と各状態。全状態 (タイトル5000/ラウンドスタート3000/ゲーム本編400/
  ラウンドクリア3500/オールクリア4000/ミス1700/ゲームオーバー1800)
  移植済み。ミス曲は前半 (8610行、終了待ち) と後半 (8630行、
  落下アニメ中に再生) に分けて変換している。
- `src/screen.c` — SCREEN 1のネームテーブル直書き層
  (LOCATE/PRINT/VPOKE相当)、共通画面 (8000行)、情報表示 (2400行)、
  ドアアニメ (6000行)。
  BASIC版は SCREEN 1 と書いてあるが、データ配置は Graphic 2
  (パターン/カラー3バンク、行ごとの色) なので、VDPレジスタを
  Graphic 2 (R0のM3) に設定し、32x24ネームテーブルをそのまま使う。
- `src/sprite.c` — PUT SPRITE / 属性VPOKE相当 (150/200/250/270/2200行)。
- `src/fall_scroll.asm` — USR2の移植。列4-27・行1-19を1文字下へ
  スクロールし最上段を消す。フンと岩石の落下はこれで動く。
- `src/bios.asm` — BIOS呼び出しの薄いラッパと、H.TIMIに割り込ませた
  フレームカウンタ (BASICの TIME 待ち相当。サウンドドライバより
  先にフックし、ドライバがチェーンする)。
- `tools/extract_program_bin.py` — program.binからパターン/カラー/
  スプライトのデータブロックを切り出す (`make data`)。USR1は
  転送だけだったので、データ埋め込みで置き換えた。

座標は16倍固定小数点、ゲームループは10フレーム待ち、など
変数の意味とテンポはBASIC版に忠実。ただし完成後の微調整で、
骨格・岩石の出現ラウンド、ミス/コウモリ/ナイフの動きの平滑化、
当たり判定の順序と判定ボックスなどはBASIC版から改良してある
(BASIC版のナイフ判定ループの不具合で当たらなかったコウモリも修正)。
openMSX (C-BIOS MSX1) と WebMSX で全5ラウンドクリアと
エンディング表示を確認済み (2026-12-17)。実機未確認。
