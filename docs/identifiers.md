# プレースホルダー識別子

サンプル固有の識別子は次の通りです。実際のプラグインではこれらを置き換えます。

**置き換えは `scripts/rename.py` で一括して行えます**（テンプレートから作ったリポジトリで、最初に 1 度だけ
実行します。Python 3 の標準ライブラリのみを使用します）。表のすべてを置き換え、拡張機能の UUID を
新しく生成し、`.vwstrings` を UTF-16LE のまま書き換えます。

```sh
python3 scripts/rename.py MyTool com.example.vectorworks.MyTool me/vectorworks-my-tool
# 引数: <名前> <バンドル ID> <アップデータが見るリポジトリ>。メニューカテゴリは既定で <名前>（--category で指定）
git status   # 書き換えたファイルと、改名した resources/ を確かめてからコミットする
```

手で置き換える場合は、次の表と、末尾の一覧のコマンドを使います。

| 種別 | 値 | 場所 |
| --- | --- | --- |
| バンドル／出力名 | `SamplePlugin` / `SamplePluginDev` | `CMakeLists.txt`、`src/BuildConfig.h`、`resources/` フォルダ名、`scripts/vw-update.sh`、`scripts/vw-update.ps1`、`.github/workflows/build.yml` |
| バンドル ID（macOS） | `com.example.vectorworks.SamplePlugin(Dev)` | `CMakeLists.txt` |
| メニューカテゴリ | `Sample` / `Sample (Dev)` | `resources/*/Strings/*.vwstrings` |
| C++ 名前空間・クラス | `SamplePlugin` / `CExtMenuSample(Update)` / `CSampleMenu(Update)_EventSink` | `src/Extensions/Ext*Menu.{h,cpp}`、`src/ModuleMain.cpp` |
| VCOM ユニバーサル名 | `CExtMenuSample(Update)_SamplePlugin(Dev)` | `src/BuildConfig.h` |
| 拡張機能 UUID | メニューコマンドごとに stable / dev 各 1 個 | `src/Extensions/Ext*Menu.cpp`（一意である必要があるため `uuidgen` で再生成） |
| リポジトリ | `min-nano/vectorworks-plugin-native-template` | `scripts/vw-update.sh` / `scripts/vw-update.ps1` / `scripts/ci-common.sh` の `VW_REPO` 既定値 |

`.vwstrings` は UTF-16LE（BOM 付き・CRLF 改行）です。編集時はエンコーディングを保持
してください。現在の識別子は次で一覧できます。

```sh
grep -rniE "sampleplugin|com\.example|CExtMenuSample|CSampleMenu" \
  --exclude-dir=.git .
```
