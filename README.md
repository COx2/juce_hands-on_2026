# juce_hands-on_2026

Qiita の記事『JUCEハンズオン2026』（全4回）で使用する、CMake 向けの最小構成テンプレートです。
サイン波を鳴らすオーディオアプリケーションを、5つのステップで作ります。
Step 5 まで進めると、スライダーで設定した音の高さと音量に合わせて、SVG で描いた波形の色や波の数が変わるアプリケーションが完成します。

- Day 1『JUCE 9の紹介と開発環境のセットアップ』：JUCE DemoRunner の起動まで（このテンプレートは使いません）
- Day 2『プロジェクトを作成してサイン波を鳴らそう』：Step 1〜2
- Day 3『スライダーでオシレータを操作しよう』：Step 3（Step 2 の完成形から始められます）
- Day 4『SVGの描画とアニメーション』：Step 4〜5（Step 3 の完成形から始められます）

## 必要なもの

- JUCE 9.0.6（`External/JUCE` に Git サブモジュールとして配置）
- CMake 3.22 以上（Visual Studio 2026 を使う場合は CMake 4.2 以上）
- Windows: Visual Studio 2026 または 2022 / macOS: Xcode 27

## 取得

```bash
git clone --recursive https://github.com/COx2/juce_hands-on_2026
```

`--recursive` を付けずにクローンした場合は、あとからサブモジュールを取得します。

```bash
git submodule update --init --recursive
```

## ビルド

### CMake コマンドで直接ビルドする（記事の手順）

```bash
# Windows (Visual Studio 2026)
cmake -G "Visual Studio 18 2026" -B build
cmake --build build

# macOS (Xcode)
cmake -G Xcode -B build
cmake --build build
```

### ビルドスクリプトを使う

上の手順を1コマンドで実行するスクリプトも用意しています。

```bash
# macOS / Linux
./build.sh            # Debug でビルドする
./build.sh Release    # Release でビルドする
```

```bat
REM Windows（既定は Visual Studio 2026）
build.bat
build.bat Release

REM Visual Studio 2022 を使う場合
set HANDSON_GENERATOR=Visual Studio 17 2022
build.bat
```

`build.sh` は macOS では Xcode プロジェクトを生成します。ジェネレータを変えたい場合は `CMAKE_GENERATOR=Ninja ./build.sh` のように環境変数で指定します。

実行ファイルは `build/NewProject_artefacts/<構成>/` に生成されます（Xcode / Visual Studio の既定は `Debug`）。

> 実行すると音が鳴り続けます。起動する前に、再生機器の音量を下げておいてください。

## 構成

```
juce_hands-on_2026/
├ External/
│  └ JUCE/               # Git サブモジュールとして取り込んだ JUCE リポジトリ（9.0.6）
├ Source/                # 記事のチュートリアルで編集していくソースコード
│  ├ Main.cpp
│  ├ MainComponent.h
│  └ MainComponent.cpp
├ Completed/             # 各ステップの完成形（Step1 〜 Step5）と一括ビルド用の CMakeLists.txt
├ CMakeLists.txt         # 記事で解説しているビルド設定
├ build.sh / build.bat   # Source/ をビルドするスクリプト
├ build_completed.sh / build_completed.bat  # Completed/ を一括ビルドするスクリプト
└ README.md
```

| パス | 内容 |
|:--|:--|
| `Source/` | 記事のチュートリアルで編集していくソースコード。Projucer の [Application]→[Audio] テンプレートと同じ内容 |
| `Completed/Step1` | Day 2：サイン波を鳴らす |
| `Completed/Step2` | Day 2：440 Hz のサイン波を鳴らす（サンプリングレートと位相） |
| `Completed/Step3` | Day 3：スライダーで音の高さと音量を変える（`std::atomic` によるスレッド間の値の受け渡し） |
| `Completed/Step4` | Day 4：SVG 画像を描画する（JUCE 9 で新しくなった SVG パーサ（lunasvg）と `juce::Drawable`） |
| `Completed/Step5` | Day 4：音の高さに合わせて SVG をアニメーションさせる（`juce::VBlankAttachment` で画面の更新ごとに SVG を組み立て直す） |

各ステップの完成形を試すには、`Completed/StepN` の `MainComponent.h` と `MainComponent.cpp` を `Source/` に上書きコピーしてからビルドします。
途中の回から始める場合は、前の回の完成形をコピーした状態から進めてください（Day 3 は `Completed/Step2`、Day 4 は `Completed/Step3`）。

```bash
# Day 3 から始める場合
cp Completed/Step2/MainComponent.h Completed/Step2/MainComponent.cpp Source/

# Day 4 から始める場合
cp Completed/Step3/MainComponent.h Completed/Step3/MainComponent.cpp Source/
```

```bat
REM Windows（コマンドプロンプト）で Day 3 から始める場合
copy /Y Completed\Step2\MainComponent.* Source\

REM Windows（コマンドプロンプト）で Day 4 から始める場合
copy /Y Completed\Step3\MainComponent.* Source\
```

### 完成形をまとめてビルドする

`Source/` を書き換えずに、`Completed/Step1`〜`Step5` をステップごとに別々のアプリケーションとして一括でビルドできます。JUCE の構成（configure）は1回だけ行い、5つのステップで共有します。

```bash
# macOS / Linux
./build_completed.sh                     # Debug で全ステップをビルドする
./build_completed.sh Release             # Release でビルドする
./build_completed.sh Debug Step3 Step5   # 指定したステップだけをビルドする
```

```bat
REM Windows（既定は Visual Studio 2026）
build_completed.bat
build_completed.bat Release
build_completed.bat Debug Step3 Step5

REM Visual Studio 2022 を使う場合
set HANDSON_GENERATOR=Visual Studio 17 2022
build_completed.bat
```

実行ファイルは `build-completed/<ステップ名>_artefacts/<構成>/` に、`HandsOn Step1` 〜 `HandsOn Step5` という名前で生成されます。
macOS / Linux でジェネレータを変えたい場合は、`CMAKE_GENERATOR=Xcode ./build_completed.sh` のように環境変数で指定します。

一括ビルドの設定は `Completed/CMakeLists.txt` にあり、リポジトリ直下の `CMakeLists.txt`（記事で解説しているもの）とは独立しています。

## ライセンス

このリポジトリのソースコード（`External/JUCE` を除く）は [MIT License](LICENSE) で提供しています。

JUCE は AGPLv3 と商用の JUCE ライセンスのデュアルライセンスで提供されています。
このテンプレートを使って作ったソフトウェアを配布する場合は、[JUCE 9 EULA](https://juce.com/legal/juce-9-licence/) を確認してください。
