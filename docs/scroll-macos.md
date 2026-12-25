# roBa の低速スクロール検証（2026-12-25）

## 観測と限界

macOS 27.2.1、Bluetooth Low Energy、右手 e40a13c（利用者申告）。
IORegistry と IOHIDElement は ID 3 の縦・横 Feature をともに logical 0..1,
physical 1..120 と表示した。該当部分は 09 48 15 00 25 01 35 01 45 78。
IOHIDDeviceGetReport(Feature,3) は 03 ff を返した。下位4ビットが Wheel、
上位4ビットが AC Pan。e40a13c の logical 0..15, physical 1..16 なら
双方 15 + 1 = 16 倍だが、Mac に残る 120 倍版の範囲外。旧 Report Map の
キャッシュと整合する。再ペアリング前後の比較までは原因を断定できない。
現在値は初期値と同じ。プローブ自身の GET から OS の自発的な GET/SET は判定できない。

最初の記録は ID 3 が685件、Wheel と Pan は全件0、CG scroll は0件。
この記録だけでは OS による再量子化を評価できない。到着間隔のうち272件は
1 ms 未満、3〜50 ms 内の中央値は14.987 ms。これはコールバック時刻であり、
ReportInterval 8000 µs や BLE の接続間隔とは別の値。ビルドの希望間隔は
6〜12（7.5〜15 ms）、peripheral latency は30、マウス送信キューは20件。
125 Hz はセンサーの設定。低速時は移動量が1出力単位に届くまで送信しない。
BLE のバッチ到着、キュー詰まり、OS 変換は別々に検証する。

HIDScrollResolution は589824（16.16 で9）。Apple 公開版
[IOHIDEventService.cpp](https://github.com/apple-oss-distributions/IOHIDFamily/blob/777ccd9698845aadf711e32d843c8c9b777431d9/IOHIDFamily/IOHIDEventService.cpp)
の既定値と一致。[IOHIDPointerScrollFilter.cpp](https://github.com/apple-oss-distributions/IOHIDFamily/blob/777ccd9698845aadf711e32d843c8c9b777431d9/IOHIDEventSystemPlugIns/IOHIDPointerScrollFilter.cpp)
は解像度と時刻を加速処理に使う。実機の AppleUserHIDEventDriver と公開版の同一性は未確認。
この9を Feature の倍率や1単位当たりのピクセル数と解釈しない。

## 再計測で確認できた変換

非ゼロの HID 333件（縦197、横136）に対して CG 333件。各系列を受信順に照合すると
全件で軸が一致し、縦は符号反転、横は同符号。全 CG イベントで IsContinuous=0。
最初の縦27件はすべて HID ±1、到着間隔の中央値は74.14 ms。先頭からの抜粋は以下の通り。

| HID 縦 | 前回からの ms | CG Delta | CG Fixed | CG Point |
|---:|---:|---:|---:|---:|
| 1 | — | -1 | -0.10001 | -1 |
| 1 | 76.69 | -1 | -0.44637 | -5 |
| 1 | 73.12 | -1 | -1.27226 | -13 |
| 1 | 105.14 | -1 | -1.56900 | -16 |
| 1 | 59.93 | -2 | -2.55980 | -26 |
| 1 | 75.17 | -3 | -3.19194 | -32 |
| 1 | 30.13 | -4 | -4.42079 | -45 |
| 1 | 105.44 | -5 | -5.10257 | -52 |

高速の縦70件は合計 HID -87、CG Point +6849。横135件は合計 HID -181、
CG Point -13905。最後の2区間は HID +16 が12件、-16 が18件。
これは報告数であり物理ノッチ数とは別。単発の横 -1 は Delta -1、Fixed -0.10001、
Point -1。今回、16報を待って1件にする挙動は見られず、整数 Delta と Point に
丸めがあっても Fixed には小数が残る。一定の換算係数では説明できない。
CG はアプリ描画前。実際の画面移動量と新しい記述子での挙動は未検証。
[Apple の FixedPtDelta 説明](https://developer.apple.com/documentation/coregraphics/cgeventfield/scrollwheeleventfixedptdeltaaxis1)
を参照。個人端末の生ログはリポジトリに含めない。

## 診断版 0aa34ae の実機結果

- 従来の2つの右手 UF2 の実バイトにも順に 120 倍、16 倍の記述子を確認。
  診断版の書込み・再接続後は USB と BLE の両方が logical 0..15,
  physical 1..16 になった。登録解除を行う前に再確認すること。
  再接続、時間経過、書込みのどれが更新を促したかは区別できない。
- USB シリアルで採取した連続区間のセンサー入力1064件、BLE 通知呼出し493件。
  全 TX が縦横16倍、get=0 set=0（起動からの累積）、ci=12（15 ms）、err=0。
  今回の接続では、Mac の自動交渉がなくても初期値16がそのまま使われた。
  一度もバインドしていない機器や旧120倍版でも同様かは未確認。
  連続サンプル差のうち833件は8 ms。センサーの読み取りとBLEは別周期。
- 実機の入力を同じ C 関数に再投入。計測開始時の端数は未知のため縦 -1 count、
  横0と推定すると493件すべての値が一致、センサー記録から TX 呼出しまで
  324件が0 ms、169件が1 ms（ms単位の時刻差）。無線遅延を含まない。
- 110808〜111408 ms の区間は合計 X=400, Y=15。冒頭 (1,0),(1,1),(1,1) で
  縦に固定され、実機で縦 -1、横0。最終版 6e11917 は最初に縦と判定しても
  |Y| < |X| ≤ 2|Y| の間だけ累積8 count まで確定を待つ。次の (1,0),(1,-1) で
  (5,1) が横に確定した。再生結果は縦0、横+10。他の区間は末尾の縦3報の
  タイミングのみ変化。実機への最終版適用と操作感は未確認。
  PMW3610_SCROLL_AXIS_CONFIRM_COUNTS=0 で厳密な4 count確定に戻せる。

## 設計

- 400 CPI、640 counts/detent、deadzone 0、hardware 125 Hz を維持。
  旧 software 方式は最初のサンプルを保留し、次まで128 ms超なら上書きした。
  hardware 方式ではこの合算を行わない。強制 awake、定期送信、補間は追加していない。
- 以前の 120 倍版で SET が無ければ 640 counts/出力となり、16倍時の1/16。
  当時の通信は未記録。120、240 倍の理論間隔は5.33、2.67 counts。
  Mac が同じ感度に正規化する証拠はなく、実用版の記述子は変更しない。
- 端数ゼロから最初の1単位を40から21 counts（約1.33 mm）に短縮。
  最近傍、ちょうど半分はゼロ側、符号付き誤差を次回に持ち越す。
  符号反転で境界付近の往復が起こり得る。一定方向では以後も40 counts
  （2.54 mm）ごと。感度と倍率固定ではこの平均間隔を短縮できない。
  反復テストは cc -std=c11 tests/scroll.c -o /tmp/test-scroll && /tmp/test-scroll で実行。
- 軸判定はサンプル単位で累積 |x|+|y| が4以上になった時点。|x|>2|y| のみ横。
  200 ms以上の停止かスクロールモード終了で次回に再判定する。
  4未満で終わった分は次のスクロール入力時に旧ストローク単独で投影し、
  端数に加える。最後の微動は次回まで保留され、次回冒頭に旧軸が1単位出る場合がある。
  無関係な下位レイヤーの解除はロックを維持。非選択軸は意図して捨てる。
- カーソル、エンコーダーの処理は e40a13c から変更していない。電流は未測定。

## 再現手順

1. [ビルド](https://github.com/klighy/zmk-config-roBa/actions/runs/51728739653)の firmware を展開。
   通常版は roBa_R-seeeduino_xiao_ble-zmk.uf2、診断版は roBa_R-scroll-trace.uf2。
   右手だけをUSB接続してリセットを素早く2回押し、表示されたドライブに片方だけをコピー。
   settings_reset は使用しない。
2. 診断版は Studio を無効化し、USB接続中も接続済みBLEを優先する。
   ls /dev/cu.usbmodem* で追加されたポートを特定し screen ポート名 115200 で開く。
   他のBLEホストを切断し、プローブを起動する前にスクロールして TX 行を確認する。
   get/set は起動以後の全プロファイルの読出し・正常書込み処理回数。RM GET/SET は
   プロファイルと論理値、S は時刻msとセンサーXY、TX は時刻ms、縦横値、現在倍率、
   回数、ci（1.25 ms単位、-1は取得失敗）、通知API戻り値。TX は無線到着を保証しない。
   ログによるタイミング変化があるため最終比較は通常版で行う。
3. 下記のプローブを実行。初回はターミナルの入力監視許可と再起動が必要な場合がある。
   キー入力は記録しない。CG 側は全デバイスを含むので、他のマウスやトラックパッドは触らない。

~~~sh
clang tools/scroll-probe.c -framework IOKit -framework CoreFoundation -framework ApplicationServices -o /tmp/roba
open tools/scroll-app.html
/tmp/roba 90 | tee /tmp/roba.log
python3 tools/scroll-summary.py < /tmp/roba.log
~~~

4. ブラウザのテストページ上で L の右隣を長押しして縦低速、縦高速、
   横低速を各5秒、離してエンコーダー3刻み。各区間は2秒空ける。
   HID は縦横とカーソル移動有無。CG は整数 delta、16.16 を double に変換した
   fixed、point の各縦横、continuous、イベント時刻ns。先頭は受信時刻ms。
   ブラウザ側は WheelEvent の単位を記録し CSS px と物理画素を区別。
   同一距離・同一速度で合計とイベント間隔を比較。イベント結合を考慮する。
5. Descriptor が古い場合は Mac で roBa の登録を解除し、roBa で該当する
   BT プロファイルだけを BT_CLR で消して再ペアリングする。他の登録は残す。
   再度 logical 0..15、physical 1..16、GET 03 ff かを確認。
   旧版比較は e40a13c に戻して同じ操作を行う。試験後は通常版に戻す。

## 連続低速の比較実験（74051e4）

16倍の通常版では初動と軸判定を変えても、連続低速のカクつきに体感差がなかった。
[比較ビルド](https://github.com/klighy/zmk-config-roBa/actions/runs/51729878572)
の roBa_R-mac64-experiment.uf2 だけが以下の実験設定を使う。

- 0..1 を1..64に対応させ、縦横とも初期値1（64倍）。GET は 03 11 を想定。
  センサー10 countごとに1単位、初回は端数ゼロから6 count。640 countで64単位。
  以前の120倍版では初期値0（1倍）だった。カーソル X/Y は従来のまま。
- Wheel と AC Pan は論理±32760、物理±910。比を36にして macOS で
  HIDScrollResolution が従来の9から36（2359296）になるか調べる。
  [Apple 公開コード](https://github.com/apple-oss-distributions/IOHIDFamily/blob/777ccd9698845aadf711e32d843c8c9b777431d9/IOHIDSystem/IOHIPointing.cpp#L853)
  に既定値の2倍を超える解像度を扱う実装がある。現在のドライバーがこのコードを
  使うか、連続イベントになるか、加速後の総移動量が保たれるかは実機で確認する。
- エンコーダーも従来の16入力単位を1 detentとして同じ倍率を適用する。
  OS が解像度を無視すると、ボールとエンコーダーの両方が速くなる可能性がある。
  その場合は通常版に戻す。16倍版の上書き後は記述子のキャッシュにも注意する。
- 比較時はUSBを抜いて BLE で接続し、上記プローブを実行する。ボール表面を
  約10 mm、約2秒かけて一方向に動かし、縦横とエンコーダーを分けて測定する。
  合計の目安は16倍版で約4単位、64倍版で約16単位。CG Point の合計と間隔も比較。

前回のセンサー1064件を同じ軸判定で再生。以下はBLE送信前の予測。
開始端数は両版とも縦−1 count、横0。送信数の増加に伴う消費電力は未測定。

| センサー時刻 ms | 16倍の報告数 | 64倍の報告数 | 間隔中央値の変化 |
|---|---:|---:|---:|
| 102661〜104583 縦 | 20 | 80 | 40 → 9 ms |
| 106379〜107975 横 | 39 | 107 | 20 → 8 ms |
| 110808〜111408 横 | 10 | 31 | 23 → 8 ms |
| 全区間 | 502 | 837 | — |

~~~sh
cc -std=c11 tests/scroll-replay.c -o /tmp/scroll-replay
/tmp/scroll-replay 16 -1 < sensor.log
/tmp/scroll-replay 64 -1 < sensor.log
~~~

### 64倍実機テスト

配布ZIPのSHA-256をActionsと照合。展開済みUF2のDescriptorを調べ、実験版のみ
Feature 最大64、WheelとPanは解像度36の範囲を含むことを確認した。
書き込み直後に同じ右手から同時に観測した内容は以下の通り。

| 接続 | Feature 範囲 | HIDScrollResolution |
|---|---|---:|
| USB | 1..64 | 2359296（36） |
| BLE | 1..16（旧） | 589824（9） |

BLE GET はすでに 03 11 だった。古いDescriptorでは両軸2倍という解釈になるが、
実機は64倍。入力元も照合する必要がある。最初の試行はBLE入力が0件で、
同時に開いた全機器対象のCG tapには縦77、横77件、すべて IsContinuous=1。
Point の絶対値は1〜8でうち104件が1。USB経由と整合するが、BLEの結果として
扱えない。旧版と回転速度を揃えていないため感度比の推定には使わない。
プローブを再ビルドし、第2引数に usb を指定するとUSB側を直接選べる。

### BLE での再ペアリング前後

同じ64倍版で USB を抜いて比較した。試行ごとに手で回しているため速度は一定ではない。

| 項目 | 再ペアリング前 | 再ペアリング後 |
|---|---:|---:|
| BLE Feature 物理範囲 | 1..16 | 1..64 |
| GET | 03 11 | 03 11 |
| HIDScrollResolution（16.16） | 9 | 36 |
| 非ゼロ HID | 48 | 105 |
| CG のうち IsContinuous=1 | 0/48 | 104/104 |

後者は縦83件・横22件の HID がいずれも±1。先頭104件はCGと順に軸・方向が一致し、
最後のHIDで記録が終了したため末尾1件の変換は未確認。Point絶対値は1〜19で54件が1。
HID入力間隔の中央値は縦135 ms、横45 ms。再ペアリングは古い記述子を解消したが、
センサー10 count未満の変位は引き続き端数として保留される。1 countは0.0635 mmで、
1 mm/sの等速なら10 countに635 msを要する。加速・補間の追加や常駐ソフトは使っていない。

### 速度調整版（1311f4b）

再ペアリング後の64倍・解像度36は、カクつきは改善したものの速すぎるという結果だった。
[速度比較用ビルド](https://github.com/klighy/zmk-config-roBa/actions/runs/51731460925)
では roBa_R-mac64-slower.uf2 だけ Wheel / Pan の物理範囲を±455に設定。
論理±32760との比は72。HIDScrollResolution は4718592を想定する。
比較対象の roBa_R-mac64-experiment.uf2 は36のまま。
どちらも Feature 03 11、400 CPI、10 count/単位、640 count/detent。
両者の区別には Feature だけでは不十分。IORegistry の HIDScrollResolution を確認する。

OSの加速曲線に対する入力スケールを変える実験であり、移動量が必ず半分になるわけではない。
同一の Wheel を使うロータリーエンコーダーは HID 上の detent 数は維持されるが、
アプリ上の感度に影響し得る。USB接続のまま試して問題なければBLEでも確認する。
BLEの値が36のままなら記述子の更新が必要。通常版に戻した場合も同様。
1 point が続く極低速域では、1イベントあたりの画面移動量をさらに下げられるとは限らない。
