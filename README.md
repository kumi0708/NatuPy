# NatuPy

**日本語** · [English](README.en.md) · [简体中文](README.zh-CN.md)　｜　[使い方](docs/USAGE.ja.md) · [モデル式](docs/MODEL.md) · [論文 PDF](paper/NatuPy_paper_ja.pdf)

胸郭の動きから、成人の3Dアバターの胸部表面がどれだけ動くかを計算する Python ライブラリです。左右それぞれ19点の変位を返します。片側の体積9種類とサポート4条件を切り替え、ブラウザや Unreal Engine で同じ入力を比較できます。

## 15秒のデモ動画

| [修正版 · 衣装3種](UE5/NatuPy-Textiles-15s.mp4) | [初版 · 動作3種](UE5/NatuPy-UE5-15s.mp4) |
|:---:|:---:|
| <a href="UE5/NatuPy-Textiles-15s.mp4"><img src="UE5/NatuPy-Textiles-cover.jpg" alt="修正版 · 衣装3種" width="220"></a> | <a href="UE5/NatuPy-UE5-15s.mp4"><img src="UE5/NatuPy-UE5-cover.jpg" alt="初版 · 動作3種" width="220"></a> |

MP4 · 1080 × 1920 · 30 fps · [画像一覧](UE5/GALLERY.md)

![UE5 の走行プレビュー。布で覆った胸部と、左右の N3 の上下変位](UE5/Studio.png)

| 目的 | 最初に開くもの | 必要な環境 |
|---|---|---|
| 手元で動きを見る | [Web ビューア](examples/viewer/README.md) | ブラウザとローカル HTTP サーバー |
| 1フレームずつ計算する | [Python の実装例](examples/character.py) | Python 3.9 以上、実行時は標準ライブラリのみ |
| 布の動きと数値を見比べる | [NatuLab](UE5/README.md) | Windows、UE 5.9、Visual Studio の C++ ゲーム開発環境 |
| FEM との誤差を調べる | [検証結果52件](validation/results.csv) | CSV を開ける環境 |

> **試験版 0.1.0**　比較対象は成人の体型1例から作った有限要素モデル（FEM）です。人体の実測データによる検証はありません。医療上の判断や衣類の性能評価には使用しないでください。

## 動きを見る

リポジトリのルートで次のコマンドを実行し、[localhost:8000](http://127.0.0.1:8000/) を開きます。走行・歩行・跳躍の3動作 × 9サイズ × 4条件、計108クリップを同梱しています。

```bash
python -m http.server 8000 --bind 127.0.0.1 --directory examples/viewer
```

UE5 では [NatuLab.uproject](UE5/NatuLab.uproject) を開き、Entry マップで Play を押します。成人対象の確認後に Enter で開始します。`M` で動作、`V` で体積、`C` でサポート条件を変更できます。`G` で3Dとグラフを切り替え、左右キーで点を選びます。

![UE5 のグラフ表示。横軸は秒、縦軸は上下変位 mm。緑が左、橙が右](UE5/Graph.png)

この画面は歩行時の N4（534.21 mL、スポブラ）です。縦線は現在時刻です。左右でピークの時刻がずれているか、上下幅に差があるかを読み取れます。表示する布の形状は近似です。グラフと CSV は布を描画する前のモデル出力を使います。

### 衣装と揺れ方

![UE5での4条件。左上からスポーツニット、花柄水着、リブ地、サテン](UE5/Textiles.jpg)

同じ体積と動作で C キーを押すと、サポート条件が変わります。Web 版と UE5 版は同じ変位データを使い、生地ごとに異なる遅れとしわを加えます。サポートなしの条件もリブ地で覆って表示します。

## Python で試す

リポジトリ直下で仮想環境を作成します。OS に合う有効化コマンドを1つ選んでください。

**Windows PowerShell**

```powershell
python -m venv .venv
.\.venv\Scripts\Activate.ps1
python -m pip install .
```

**macOS / Linux**

```bash
python3 -m venv .venv
source .venv/bin/activate
python -m pip install .
```

### 0.1秒だけ入力を変える

最初の呼び出しで静止状態を登録し、続く6フレームだけ上下方向の入力を変えます。静止入力に戻した後も変位が残り、時間とともに減衰する様子を確認できます。

```python
from natupy import AT_REST, SwayModel

model = SwayModel(400, "bra", adult=True, side="L")
dt = 1 / 60
model.step(dt, AT_REST)
for frame in range(60):
    drive = (0, -12.0, 0, 0, 0, 0, 0, 0, 0) if frame < 6 else AT_REST
    delta = model.step(dt, drive)
    if frame in (5, 14, 29, 59):
        print(f"{(frame + 1)*dt:.2f} s   N3   {1000*delta['N3'][1]:+.3f} mm")
```

```text
0.10 s   N3   -2.048 mm
0.25 s   N3   -0.443 mm
0.50 s   N3   -0.021 mm
1.00 s   N3   -0.004 mm
```

`step` の結果は立位からの相対変位です。胸郭座標での位置が必要なら `model.positions(delta)` を使います。別の動作を始めるときは `model.reset()` を呼びます。

### アニメーションから入力を作る

`positions` は胸郭原点のワールド位置（m）、`rotations` は体の左・上・前を各列に並べた 3 × 3 回転行列です。以下は同じフレーム数の2配列がある場合の例です。

```python
from natupy import SwayModel, drive_from_poses

drives = drive_from_poses(positions, rotations, fps=60, loop=True)   # 胸郭のアニメーション
model = SwayModel(400, "sports", adult=True, side="L")
for d in drives:
    moved = model.step(1 / 60, d, arm=0.0)      # 単位は m、胸郭に固定した座標
    print(moved["N3"])                          # 先端の（左, 上, 前）
```

`python examples/character.py` で、胸の骨から頂点を動かすまでの全部の例が動きます。
座標のそろえ方（Blender・Unity・Unreal・glTF）、骨の向きの直し方、キャラクターへの反映、困ったときの対処は、
**[詳しい使い方](docs/USAGE.ja.md)** にまとめています。コマンドではCSVを入れてCSVを受け取ります。

```bash
natupy validation/run_unseen.csv --volume 400 --condition bra --adult -o out.csv
```

### 入力

| 値 | 意味 |
|---|---|
| `drive[0:3]` | 重力 − 胸郭の加速度（m/s²）。立って止まっていれば `(0, -9.80665, 0)` |
| `drive[3:6]` | 回る速さ（rad/s） |
| `drive[6:9]` | 回る速さの変化（rad/s²） |
| `arm` | 腕の振り（−1〜1）。`arm_swing(左の角度, 右の角度)` で上腕の角度から作れる |

どれも胸郭に固定した座標で、x=体の左、y=上、z=前です。原点は体の中心線上に置き、立ったときの先端が `model.rest["N3"]` に来るように合わせます。
左右それぞれに1つずつ作り、別の動きに移るときは `reset()` を呼びます。
入力には加速度が入るため、計測した動きは先になめらかにしてください。

### サイズ

片側の体積（mL）で 100、200、300、400、534.21、635.07、743.54、859.93、**984.55（最大）** です。ほかの値はエラーになります。

目安として、片側体積ごとの FEM 組織質量（密度 0.935 g/mL）と、一般的な片胸カップ容積表（70A ≒ 約240 mL〜70H ≒ 約1,000 mL）に基づく日本サイズのカップ目安を下に示します。
同じ体積でもアンダーが1段階変わるごとにカップはおおよそ1文字ずれ（アンダー75なら約1カップ小さめ）、ブランドや形でも大きく変わるため、あくまで見当を付けるための目安です。モデルが知っているのは体積だけです。
どのサイズも4条件（`none`、`bra`、`sports`、`bikini`）すべてで使えます。

| 片側の体積（mL） | FEM質量（片側・g） | カップ目安（アンダー70） | カップ目安（アンダー65） |
|---|---|---|---|
| 100 | 94 | A以下 | AA〜A |
| 200 | 187 | A | A〜B |
| 300 | 281 | B | C |
| 400 | 374 | C | D |
| 534.21 | 499 | D〜E | E〜F |
| 635.07 | 594 | E | F |
| 743.54 | 695 | F | G |
| 859.93 | 804 | G | H |
| **984.55（最大）** | 921 | H | I |

### 揺れを強くする

```python
SwayModel(400, "bra", adult=True, softness=1.5, damping=0.5)
```

| パラメータ | 範囲 | 効き方 |
|---|---|---|
| `softness`（柔らかさ） | 1（標準）〜2 | 大きいほど揺れの幅が増える。幅はおよそ同じ倍率になる |
| `damping`（減衰） | 1（標準）〜0.25 | 小さいほど、止まった後の揺れが長く残る |

見た目の調整用です。FEMと比べたのは標準の値だけです。[どのくらい変わるか](docs/USAGE.ja.md#6-揺れを強くする)


## 胸郭の動きが表面の変位になるまで

```mermaid
flowchart LR
  A["Thorax poses"] --> B["drive_from_poses"]
  B --> C["SwayModel × 2"]
  D["CSV + arm swing"] --> C
  C --> E["38 × XYZ"]
  E --> F["Three.js · JSON"]
  E --> G["UE5 · binary"]
  E --> H["CSV · mm"]
```

![有限要素解析の変位分布と、白で重ねた19個の出力点](docs/banner.png)

有限要素解析には2,688個の六面体要素が使われました。実行時には [36組の係数](src/natupy/data) から指定した1組を読み、[SwayModel](src/natupy/model.py) が次の順に計算します。

1. **胸郭の回転を考慮する。** 重力から並進加速度を引いた入力に、角加速度・遠心・コリオリの各項を加えます。立位静止時の重力成分を差し引くため、静止時の駆動力はゼロです。
2. **5自由度の運動を解く。** 皮膚や布が張る効果を、引っ張る方向だけに働く12本の非線形要素で近似します。フレーム間の入力を線形補間し、最大2 ms 刻みで半陰的に積分します。
3. **19点に変換する。** 内部状態、二次項、腕振りなどを点ごとの係数で合成し、大変位を滑らかに制限します。過去の入力から作った196成分で FEM との差を補正します。この回帰補正は学習時と異なる動作で誤差が増える可能性があります。

![静止時の出力点を正面と側面から見た図](docs/points.svg)

上から T・U・M・N・B の5行で、数字は内側から外側に増えます。先端の `N3` は `POINTS` の添字14です。左右で独立したモデルを作ると、右側の入力と出力の反転はライブラリが処理します。

### データ形式と単位

| 境界 | データ | 単位・順序 |
|---|---|---|
| CSV 入力 | `t,fx,fy,fz,wx,wy,wz,ax,ay,az,p` | 秒、m/s²、rad/s、rad/s²、腕振り。時刻は単調増加 |
| Python 出力 | 片側19点 × 3軸 | m、左・上・前 |
| CSV 出力 | 時刻と57成分 | 秒、mm。`--side R` で右側を指定 |
| UE5 Blueprint | `DisplacementsCM(Right)` | cm、前・右・上。`(x,y,z) → 100(z,−x,y)` |

[Web 用の生成処理](examples/viewer/bake.py) は合成した周期動作を60 Hz で3周慣らし、4周目を JSON に保存します。[UE5 変換処理](UE5/convert.py) は先頭に静止位置114個、続いて各フレームに時刻1個・変位114個・姿勢3個をリトルエンディアンの倍精度で書きます。N フレームのファイルサイズは `8 × (114 + 118N)` バイトです。

[UE5 の描画処理](UE5/Source/NatuLab/ChestView.h) は38点の距離に応じて変位を補間し、224 × 89 頂点の表面を作ります。[Chaos Cloth](UE5/Source/NatuLab/Jersey.h) は56 × 22 点で自己衝突を計算します。標準クリップの再生は Python 不要です。独自の動作は `UE5/Saved/input.csv` を用意し、`M` で `input` を選択します。[render.py](UE5/render.py) が `UE5/Saved/NatuPy/` 内の `L.csv` と `R.csv` を上書きします。

## FEM との比較

![未学習の走行1周期における N3 の上下変位。破線が FEM、実線が NatuPy](docs/run-comparison.svg)

400 mL・`bra` の未学習走行では、N3 の最大値と最小値の差は FEM が **37.123 mm**、NatuPy が **33.307 mm** です。上下幅を **3.816 mm** 小さく予測しました。一方、全時刻・19点・3軸の各成分を対象にした二乗平均平方根誤差（RMSE）は **1.226 mm** です。上下幅だけではピーク時刻のずれを検出できないため、波形も併せて確認してください。

[比較用の入力](validation/run_unseen.csv) · [FEM の参照値](validation/fem/400_bra_run_unseen.csv) · [図を再生成するコード](validation/plot_readme.py)

走り1周期の、先端の上下幅です（mm、FEM → このモデル）。新しい動きでの実力は「初めての走り」で見てください。

| サイズ | 条件 | 初めての走り | 調整に使った走り |
|---|---|---|---|
| 400 mL | なし | 57.4 → 61.1（+6%） | 52.7 → 54.4 |
| 400 mL | ブラ | 37.1 → 33.3（−10%） | 22.4 → 22.5 |
| 400 mL | ビキニ | 49.4 → 42.9（−13%） | 37.7 → 34.5 |
| 400 mL | スポブラ | 30.2 → 18.5（−39%）※ | 18.9 → 13.9 ※ |
| 743.54 mL | なし | 84.8 → 97.2（+15%）※ | 84.8 → 84.2 |
| 743.54 mL | ブラ | 73.7 → 60.3（−18%） | 51.8 → 50.8 |
| 743.54 mL | ビキニ | 73.8 → 74.4（+1%）※ | 65.9 → 66.5 |
| 743.54 mL | スポブラ | 54.8 → 46.5（−15%）※ | 39.7 → 38.1 ※ |

※ FEM側の計算が怪しい組です（要素のつぶれ、または布の交差）。

ゆるやかなダンスでは、9サイズすべてを比べました。調整外の動きで初めて評価した21組の平均誤差は、
19点のRMSEで0.61 mm、先端の上下幅で0.59 mmです。

`python validation/validate.py` で、`validation/fem/` のFEMの変位から52件の比較をすべて計算し直せます
（[結果](validation/results.csv)）。

### 限界

- **スポブラは、まだ当てになりません。** 走りでは揺れが小さく出すぎます
- 984.55 mLより大きいサイズと、間のサイズは使えません。大きいほうの2サイズは、ダンスでしかFEMと比べていません
- 右側は左側の鏡写しです。右側だけのFEMは計算していません
- 腕を上げる、触れる、寝る、逆さになる動きは扱えません
- 大きな回転ジャンプや、走りより強い衝撃は、同梱の検証に入っていません
- コマ数で結果が変わります。167 fpsの入力と比べ、走りの先端の幅は60 fpsで1〜4%、30 fpsで4〜12%小さく出ました。60 fps以上で使ってください
- FEMは、大人の体型1つ、材料の値1組、粗いメッシュで計算しています。実際の体には個人差があります

## 論文

式の導出、係数の決め方、検証の詳細は論文にまとめています。

> るー「3Dアバター適用に向けた胸部動的FEM変位応答の非線形簡易式フィッティング」2026年12月29日（3ページ）
> [日本語版](paper/NatuPy_paper_ja.pdf) · [英語版](paper/NatuPy_paper_en.pdf)

| 論文での呼び方 | NatuPyでは |
|---|---|
| 個別式 | `SwayModel` の標準設定（`softness=1`、`damping=1`） |
| 新規走行入力 / 旧走行入力 | `validation/run_unseen.csv` / `run_fitted.csv` |
| 初検証・調整・追加と既評価（ダンス） | `validation/results.csv` の `unseen`・`fitted`・`development` |

論文にある、9サイズの間を補う計算（`coeff_root`）は、NatuPyには入っていません。

## 大人の体だけに

大人の体を表すモデルです。使うときに `adult=True` の指定が必要です。大人のキャラクターだけに使ってください。
これは作者からのお願いで、ライセンスに条件を足すものではありません。

## 開発

```bash
python -m pip install pytest
pytest
python validation/validate.py --check
python validation/plot_readme.py
```

テストでは、36組すべてを元の研究用コードの出力と比べます（差は1e-6 mm以内）。

## ライセンス

コード、係数、FEMの変位のすべてが [MIT](LICENSE) です。
Copyright (c) 2026 るー（X: [@ru__ru__ru__ru](https://x.com/ru__ru__ru__ru)）

検証用の動きの1つは、別のMITのプロジェクトをもとにしています（[THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md)）。


[Three.js license](examples/viewer/LICENSE-three) · [NatuPy license](examples/viewer/LICENSE-NatuPy)
