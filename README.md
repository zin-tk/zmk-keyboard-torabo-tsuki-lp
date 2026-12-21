[torabo-tsuki LP](https://github.com/sekigon-gonnoc/torabo-tsuki-lp)用のZMKファームウェア

* `_central` がついている uf2 をトラックボールがついている方に、`_peripheral` を反対側に書き込んでください
* キーマップは keymap-editor および [DYA Studio](https://studio.dya.cormoran.works) で編集できます

## DYA Studio

ZMK Studio 互換の Web UI で、キーマップに加えてマクロ・コンボ・トラックボール・
BLE 接続・各種設定を実機に書き込まずに変更できます。
Chrome / Edge で USB (Web Serial) または Bluetooth (Web Bluetooth) 接続します。

ロック (`CONFIG_ZMK_STUDIO_LOCKING`) は無効にしてあるので、接続すればそのまま編集できます。
ただし BLE 接続時は、BT レイヤーの `&studio_unlock` を押してキーボードを
ダイレクトアドバタイジング状態にしないとブラウザから見つけられません。

有効にしているタブと機能:

| タブ | 使えること |
| --- | --- |
| Keymap | キー割り当て・レイヤー編集、押下キーのリアルタイム表示、初期キーマップとの差分 |
| Macro / Combo | マクロとコンボの作成・編集。キーマップの既定コンボもここから編集できる |
| Trackball | ポインタ感度・回転・スクロール・軸スナップ・有効レイヤー・自動マウスレイヤー |
| Connection | BLE プロファイルの命名・切替・解除 |
| Settings | アイドル / ディープスリープ時間、詳細設定 |
| Troubleshooting | バッテリ、ファームウェア情報、稼働時間、再起動要因 (Watchdog) |

既定のコンボは `config/keymap.keymap` の `runtime_combo_defaults` に書いてあり、
書き込み直後から有効です。Web で変更するとそちらが優先され、Reset で初期値に戻ります。

トラックボールのセンサーは PAW3222 で、DYA の PMW3610 用ドライバ RPC には対応しません。
そのため CPI などセンサー固有の設定は Web からは変更できず、
`zmk-module-runtime-input-processor` が扱う感度・回転・スクロール側で調整します。

構成の詳細は [DYA Studio 開発者ガイド](https://dya-studio-dev.cormoran707.workers.dev/developer-guide) を参照してください。

## ビルド構成

| artifact | 用途 |
| --- | --- |
| `right_central_modules` / `left_peripheral_modules` | 普段使う構成。右はトラックボール + KDK マウスクリックモジュール (LED エクステンダー経由)、左は 4 方向スイッチモジュール + 高分解能ダイヤルモジュール (LED エクステンダー経由) |
| `right_central` / `left_peripheral` | 標準構成 (右トラックボール)。モジュールを外した状態の予備 |
| `settings_reset` | 設定消去用 |

どちらも**左右セットで書き込んでください**。`_modules` と標準構成を左右で混ぜると、モジュールのキーが効きません。
左の 4 方向スイッチとダイヤルの押し込み、右の KDK のボタンは、DYA Studio の Keymap タブで割り当てを変えられます。

## 4 方向スイッチモジュール

左ペリフェラルに [4 方向スイッチモジュール](https://github.com/sekigon-gonnoc/4-direction-switch-module) を、
トラックパッドと同じ FPC コネクタ (J101) につなぐ構成です。FPC ケーブルは 6 ピン 0.5mm ピッチの同一面です。

* 上下左右と中央の押し込みの 5 キーです
* fork 元の snippet の向きは、モジュールの FPC コネクタを右下に置いた状態が基準です。この構成は 180 度回して
  取り付けるので、`kscan-4-direction-switch-rotate180` で上と下、左と右を入れ替えています
* 初期の割り当ては、`layer_mac` などで上下左右がスクロール、押し込みが中クリックです (`config/keymap.keymap`)
* ビルドは fork 元の `kscan-4-direction-switch` (左) と `kscan-4-direction-switch-central` (右) の snippet を使います。
  `kscan-4-direction-switch-wakeup` は、左側がキー入力でスリープから復帰するために足しています

## 高分解能ダイヤルモジュール

左ペリフェラルの BMP Boost に LED エクステンダーを付け、その FPC に
[高分解能ダイヤルモジュール](https://github.com/sekigon-gonnoc/hires-dial-module) をつなぐ構成です。
FPC ケーブルは 6 ピン 0.5mm ピッチの同一面です。4 方向スイッチモジュールと一緒に使います。
LED エクステンダーの 3 色 LED は、右側と同じように左側の電池残量と接続状態を示します。

| 層 | 回すと | 1 回転あたり |
| --- | --- | --- |
| `layer_mac` | 縦スクロール | 約 20 ノッチ |
| `layer_win` | 縦スクロール (滑らか) | 1275 カウントをそのまま |
| `layer_symbol` | 音量 | 20 ステップ |
| `layer_function` | 横スクロール | 約 20 ノッチ |

* その他の層は、下の層の割り当てになります
* スクロール (縦・横) は向きを逆にし、速さを半分にしています (`split-input-hires-dial-scroll`)。
  表の「1 回転あたり」はこの半分になります
* スクロールの速さは DYA Studio の Trackball タブの `dial` で変えられます (初期値 1/2)。
  Mac と Windows の両方の層に効きます
* 回転の割り当ては DYA Studio では変えられません。`config/keymap.keymap` の末尾の `sensor-bindings` を
  直して再ビルドします。押し込みは `layer_mac` などで中クリックで、DYA Studio で変えられます
* macOS は滑らかなスクロールに対応しないので、`layer_mac` は間引いています
* Windows の Radial Controller (Surface Dial) 機能は使いません。ドライバのこの部分が ZMK v0.3 向けで、
  この fork の ZMK ではビルドできないためです (`split-input-hires-dial-no-radial`)
* ビルドは、左に `led-plus led-extender hires-dial-led-extender`、右に
  `split-input-hires-dial split-input-hires-dial-no-radial` を足します。fork 元の `input-hires-dial` は
  本体の J101 につなぐ構成で、4 方向スイッチとピンが重なるので使いません

## トラックパッド

左ペリフェラルの J101 に sekigon 氏の mini トラックパッド (IQS7211E) を接続する構成です。
ドライバの scroller-mode を使い、指の移動をそのままホイールとして送ります。

* 縦スクロール専用です (横スクロール帯は無効にしてある)
* どのレイヤーでもスクロールします。キーマップの設定は不要です
* 1 本指タップで左クリックになります。2 本指タップは無効です
* スクロール速度は DYA Studio の Trackball タブの `trackpad` で変更できます (既定 1/6)
* Windows (WIN レイヤー = BT1/BT2) のときだけ、さらに `tp_win` の倍率が掛かります (既定は等倍)
* スクロールの向きは DYA Studio からは変更できません。
  逆なら `snippets/input-trackpad-mini/input-trackpad-mini.overlay` に `v-invert;` を足して再ビルドします

`build.yaml` には含めていません。使うときは、左に `studio-rpc-usb-uart input-trackpad-mini input-split`、
右に `studio-rpc-usb-uart split-central input-trackball input-listener input-split-trackpad-listener` の
ビルドを足します (左右セット)。

## LED エクステンダーと KDK マウスクリックモジュール

右セントラルの BMP Boost に [BMP Boost LED Extender](https://github.com/sekigon-gonnoc/BLE-Micro-Pro/tree/master/bmp-boost) を付け、
その FPC に [KDK マウスクリックモジュール](https://github.com/sekigon-gonnoc/kdk-mouse-click-module) をつなぐ構成です。

* 起動時に LED エクステンダーの 3 色 LED が、電池残量 (2 秒) と接続状態 (1 秒) を順に点滅で示します
  ([zmk-rgbled-widget](https://github.com/caksoylar/zmk-rgbled-widget))。本体のステータス LED も従来どおり点滅します
  * LED は赤・黄・緑の 3 灯で、widget の色名 (赤 / 緑 / 青) に `led-plus` が 赤 / 黄 / 緑 の LED を当てています。
    そのため色名と実際の色は次のようにずれます
    | widget の色 | 点く LED | 意味 |
    | --- | --- | --- |
    | 緑 | 黄 | 電池 80% 以上 |
    | 黄 (赤 + 緑) | 赤 + 黄 | 電池 20〜80% / 接続待ち (アドバタイズ中) |
    | 赤 | 赤 | 電池 20% 未満 / 切断 |
    | 紫 (赤 + 青) | 赤 + 緑 | 電池を取得できない |
    | 青 | 緑 | 接続済み |
  * 電池が 5% 以下だと、電池の変化のたびに赤が点滅します
* マウスクリックモジュールのボタン 1 が左クリック、ボタン 2 が右クリックです (全レイヤ共通)
* 2 つのボタンはキーとして扱うので、DYA Studio の Keymap タブで割り当てを変えられます
  (各レイアウトの下側に表示)。キー位置は末尾に足しているので、既存の割り当てはそのまま残ります
* FPC ケーブルはモジュールの指定どおり同一面のものを使ってください。逆面ではボタンを正しく読めません
* ビルドは `led-plus kdk-mouse-click led-extender` の順に snippet を指定します。`led-plus` は FPC の P0.17 / P0.21 を
  i2c (トラックパッド用) にするため、ボタンと同じピンを使う `kdk-mouse-click` で i2c1 を無効に戻しています (`led-plus` より後に置く)

## PC でのキーマップ確認

実機に書き込まずに打鍵結果を確認できます。詳細は [tests/README.md](tests/README.md)。

```bash
./tests/env/setup.sh   # 初回のみ
./tests/run.sh
```
