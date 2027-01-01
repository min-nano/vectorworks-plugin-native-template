# 構成

```
CMakeLists.txt              macOS / Windows 両対応の CMake ビルド
src/
  ModuleMain.cpp            モジュールのエントリポイント。拡張機能を登録する
  Extensions/ExtMenu.{h,cpp}  アラートを表示するメニューコマンド
  Extensions/ExtUpdateMenu.{h,cpp}  更新を確認するメニューコマンド（stable は新しい
                            安定版の確認、dev はブランチの選択）
  Updater.{h,cpp}           同梱した更新スクリプトを起動してアップデートを駆動する
                            （macOS: vw-update.sh / Windows: vw-update.ps1）
  BuildConfig.h             stable / dev の識別切り替えスイッチ（VW_DEV_BUILD）
  PluginPrefix.h            共有プレフィックスヘッダ（SDK を取り込む）
  Module-Info.plist.in      バンドルの Info.plist テンプレート（macOS 専用・ビルド
                            ごとに埋める）
resources/
  SamplePlugin.vwr/…             stable プラグインのメニュー文字列
  SamplePluginDev.vwr/…          dev プラグインのメニュー文字列
scripts/
  vw-update.sh              CI ビルドをダウンロード／インストールする（macOS 用。
                            バンドルに同梱され、プラグインから起動される）
  vw-update.ps1             同上の Windows 版（PowerShell。.vlb の隣に同梱される）
  ci-wait.sh                CI の完了を待って exit する（ci-common.sh が待機の土台）
  lint.sh                   ローカルで全 lint（clang / cmake / yaml / shell …）
                            を実行する（CI と同じチェック。--fix で自動修正）
  rename.py                 テンプレートの識別子を自分のものへ一括で置き換える
                            （最初に 1 度だけ。docs/identifiers.md）
CLAUDE.md                   Claude Code で作業するときの規約
docs/                       README から分けた説明（ビルド・インストール・テスト・CI・
                            lint・自動アップデートなど）と、他のリポジトリからの知見の
                            反映の台帳（upstream-sync.md）
.clang-format               C/C++ フォーマット規則（タブ・Allman ブレース等）
.clang-tidy                 C/C++ 静的解析チェックの設定（WarningsAsErrors）
.cmake-format.yaml          CMake の整形（cmake-format）＋ lint（cmake-lint）設定
.yamllint.yaml              YAML の構造スタイル（yamllint）設定
PSScriptAnalyzerSettings.psd1  PowerShell 静的解析（PSScriptAnalyzer）のルール設定
tools/requirements.txt      pip で入れる検査のツールの版とハッシュ（lint.yml が照合する）
.editorconfig              エディタ側のインデント／改行／文字コード規則
.editorconfig-checker.json  上記を CI で強制する editorconfig-checker の設定
.github/workflows/build.yml CI: macOS（Apple Silicon）と Windows でビルドする
.github/workflows/lint.yml  CI: ソース／非ソースを問わずコーディング規則を強制
```

同じソースから、1 つのスイッチ（`VW_DEV_BUILD`、`src/BuildConfig.h` を参照）で
**共存できる 2 つのプラグイン**をビルドします。

- **`SamplePlugin`** — *stable* プラグイン。`main` からビルドされます。
  メニューカテゴリは **Sample**。
- **`SamplePluginDev`** — *dev* プラグイン。フィーチャー／PR ブランチから
  ビルドされます。メニューカテゴリは **Sample (Dev)**。

プラグインの入れ物はプラットフォームで異なります。

- **macOS** — `<name>.vwlibrary` バンドル。`.vwr` リソースはバンドル内
  （`Contents/Resources`）に含まれます。
- **Windows** — `<name>.vlb` モジュール（DLL）。`.vwr` リソースは同名の別ファイルと
  して `.vlb` の隣に置かれます（SDK の Windows での作法）。

出力名・`.vwr` 識別子・VCOM ユニバーサル名・拡張機能 UUID がそれぞれ別々なので、
両方を同時にインストールしてロードできます — stable は通常利用に、dev は作業中の
ブランチを試すために使えます。各プラグインの「起動確認」コマンドは、アラート内に自分の
チャンネルとビルドコミットを表示します。そのコミットは、判別できるよう各ビルドに
刻まれます（macOS はバンドルの `Info.plist` の `VWBuildChannel` / `VWBuildCommit`、
Windows は `.vlb` の隣の `<name>.commit` ファイル）。アップデータはこれを読んで何が
インストールされているかを判別します。

各メニューコマンドの表示テキストは、それぞれの `resources/<name>.vwr` フォルダから
来ます。ビルド時に SDK の `BuildVWR` ツールがこれをパッケージするので（macOS は
バンドル内の `Contents/Resources/<name>.vwr`、Windows は `.vlb` の隣の
`<name>.vwr`）、各プラグインは自己完結しています。
