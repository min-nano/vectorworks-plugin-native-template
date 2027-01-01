# 自動アップデート

更新の確認は、メニューコマンド「**アップデータを確認**」を実行したときだけ行います。Vectorworks の
起動時には確認しません（[理由](#起動時に確認しない理由)）。

アップデートはコマンドラインではなく、**プラグイン自身がネイティブの Vectorworks
ダイアログ**（`gSDK->AlertInform` / `gSDK->AlertQuestion`、およびドロップダウン選択は
`VWFC::VWUI::VWDialog` + `VWPullDownMenuCtrl`）を表示して行います（`src/Updater.cpp`）。ネットワーク・インストールなどの実処理（GitHub API の参照・
ダウンロード・`Plug-Ins` へのインストール）は**プラットフォームごとの更新スクリプト**
に集約され、ビルド時にインストール物と一緒に**同梱**されます:

- **macOS** — `scripts/vw-update.sh`（bash）。バンドル内の
  `Contents/Resources/vw-update.sh` に入り、隔離解除とアドホック再署名も行います。
- **Windows** — `scripts/vw-update.ps1`（PowerShell）。`.vlb` の隣に入ります。

プラグインはこのスクリプトを**非対話モード**（`q-stable` / `q-dev` / `do-install`）で
呼び出して結果を受け取り、ユーザーへの表示はすべて自前のネイティブダイアログで行う
ため、利用者がターミナルを開く必要はありません。どちらの OS でも
`src/Updater.cpp` の同じフロー・ダイアログが動き、変わるのは「自分の場所を特定する
方法（macOS は `dladdr`、Windows は `GetModuleFileName`）」と「起動するスクリプト」
だけです。

チャンネルごとに挙動が異なります。どちらも、確認した結果（最新である・確認できなかった、を含む）を
必ず表示します。押しても何も起きないと、最新なのか動いていないのかを区別できないためです。

- **stable（`SamplePlugin` / main）** — より新しい安定版ビルドがないかを確認します。新しいビルドが
  あれば `AlertQuestion` で「インストールしますか？」と尋ね、選ばれた場合だけインストールします。

- **dev（`SamplePluginDev` / ブランチ）** — 使用するビルドを**ネイティブのプルダウン
  ダイアログ**（`VWFC::VWUI::VWDialog` + `VWPullDownMenuCtrl`、`src/Updater.cpp` の
  `CBuildPickerDialog`）で問い合わせます。1 つのドロップダウンに候補を一覧表示します:
  - 先頭は**インストールされているビルド**（branch / commit、「インストール済み」と明示）。
  - 続いて**他のブランチのプレリリース**（インストール済みと同じコミットは除外）。
  - **インストール済み（先頭）を選ぶ／キャンセル** → 何もしません。
  - **別のブランチを選ぶ** → それをインストールします。

  「インストール済み」はディスク上のビルドで判定します。再起動を後に回して別のビルドが未反映の
  ままでも、いま動いているビルドが候補に並ぶので、そこへ戻せます。

コンパイル済みプラグインは起動時にしか読み込まれないため、インストールの後に**再起動するかを
尋ねます**。「再起動」を選ぶと、Vectorworks 自身に終了と起動し直しを依頼します（SDK の
`CloseAllFilesAndQuitVectorworks`）。開いているファイルは通常どおり保存を確認し、そこで取り消せば
Vectorworks は終了しません。「後で」を選んだ場合は、次に起動したときに反映されます。

macOS ではバンドルの隔離解除とアドホック再署名をスクリプトが行います。Windows では実行中の
`.vlb` を削除できない（メモリにマップされている）ため、スクリプトは古い `.vlb` をいったん退避
（リネーム）してから新しいものを書き込みます。退避ファイル（`*.old-*`）は次回の更新時に
掃除します。

プラグイン経由の更新は、**実行中のモジュール自身が置かれているフォルダ**（＝Vectorworks
が実際に読み込んだ `Plug-Ins`）へインストールします（`src/Updater.cpp` が自分のパスを
解決し ― macOS は `dladdr`、Windows は `GetModuleFileName` ― `VW_PLUGINS_DIR` として
スクリプトに渡します）。ユーザフォルダを既定と違う場所に設定していても、読み込まれて
いるコピーを直接置き換えるので更新が確実に反映されます。なお手動 CLI（下記）は既定
パスを使うため、ユーザフォルダが独自の場合は `VW_PLUGINS_DIR` を実際の場所に合わせて
実行してください。

リポジトリは公開なので、認証や追加ツールは不要です。各スクリプトは OS 標準のものだけ
を使います — macOS は `curl`・`plutil`・`unzip`・`codesign`・`xattr`・`osascript`
（`osascript` は下記の手動 CLI パスのみ）、Windows は PowerShell 組み込みの
`Invoke-RestMethod` / `Invoke-WebRequest` / `Expand-Archive`。

プラグインを経由せず、スクリプトを直接実行することもできます（手動確認・トラブル
シュート用。macOS の CLI パスは osascript ダイアログ、Windows の CLI パスはコンソール
プロンプトを使います）:

```sh
# --- macOS (bash) -----------------------------------------------------------
# stable チャンネル（main → SamplePlugin）:
./scripts/vw-update.sh stable
# dev チャンネル — どのブランチのビルドを入れるか選ぶ（→ SamplePluginDev）:
./scripts/vw-update.sh dev
# 引数なし（または Finder でダブルクリック）: 最初にチャンネルを尋ねます。
./scripts/vw-update.sh
# プラグインが内部的に使う非対話モード（ダイアログなし・機械可読出力）:
./scripts/vw-update.sh q-stable                # stable の状態を表示
./scripts/vw-update.sh q-dev                   # dev ビルド一覧を表示
./scripts/vw-update.sh do-install <url> <name> # ダウンロードしてインストール
```

```pwsh
# --- Windows (PowerShell) ---------------------------------------------------
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1 stable
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1 dev
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1          # チャンネルを尋ねる
# 非対話モード（プラグインが使うもの。stable/dev/do-install は sh 版と同じ契約）:
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1 q-stable
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1 q-dev
powershell -ExecutionPolicy Bypass -File scripts\vw-update.ps1 do-install <url> <name>
```

環境変数で上書き可能: `VW_REPO`（owner/repo）、`VW_PLUGINS_DIR`（インストール先）。
2 つのチャンネルは別名のプラグインをインストールするので、stable と dev が互いを
上書きすることはありません。

## 起動時に確認しない理由

以前のテンプレートは、プラグインの読み込み中（`plugin_module_main`）に確認していました。次の理由で
やめています。起動時の確認を復活させないでください。

- **再起動を Vectorworks に依頼できない。** 派生したプラグイン
  （[vectorworks-plugin-import-ifc-homeskz](https://github.com/min-nano/vectorworks-plugin-import-ifc-homeskz)）の
  macOS の実機では、読み込み中に `CloseAllFilesAndQuitVectorworks` を呼ぶと、再起動の有無に
  かかわらず「サポートファイルの読み込みに失敗しました。」で異常終了しました。Vectorworks が完全に
  動いている最中に呼べば、この問題は起きません。
- **起動のたびにネットワークを待つ。** 更新が無いときも、確認の時間だけ起動が遅れます。
