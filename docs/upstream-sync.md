# 他のリポジトリからの知見の反映

このテンプレートは、実際に開発しているプラグインのリポジトリで得られた知見を定期的に
取り込み、古くなり過ぎないように保ちます。本ページは、その**台帳**です。どこまで確認したか・
何を取り込んだか・何が残っているかを記録し、次の回は「前回確認したコミット」から先だけを
見れば済むようにします。

## 確認する元

| リポジトリ | 見るもの |
| --- | --- |
| [vectorworks-plugin-import-ifc-homeskz](https://github.com/min-nano/vectorworks-plugin-import-ifc-homeskz) | テンプレートから派生した本番のプラグイン。ビルド・CI・リリース・自動アップデート・設定ファイル・規約（`CLAUDE.md`） |
| [vectorworks-plugin-command-line-interface](https://github.com/min-nano/vectorworks-plugin-command-line-interface) | もう 1 つの C++ プラグイン（＋ Go の CLI）。CI・SDK の取得とキャッシュ・整形と検査・配布（`vw2026 install` のマニフェスト） |
| [vectorworks-developer-sdk-reference](https://github.com/min-nano/vectorworks-developer-sdk-reference) | `Findings/`（SDK の実測知見）。テンプレートのコードが依っている挙動が変わっていないか |

## 進め方

1. 各元の `main` の、下表「前回確認したコミット」から先の変更を読む
   （`git log <前回>..origin/main`）。
2. **プラグイン固有でないもの**（ビルド・CI・リリース・アップデータ・設定ファイル・規約・SDK の
   落とし穴）を選び、テンプレートの形（`SamplePlugin` / `SamplePluginDev`）に直して取り込む。
3. 実機でしか確かめられないもの（`src/`・同梱スクリプト）は下書きの PR にし、実機確認を待つ。
   CI・文書・設定だけのものは CI が通ればマージしてよい。
4. 本ページの表と「残っているもの」を更新する（同じ PR で）。

## 前回確認したコミット

| リポジトリ | コミット | 日付 |
| --- | --- | --- |
| vectorworks-plugin-import-ifc-homeskz | `60c02f6` | 2026-12-20 |
| vectorworks-plugin-command-line-interface | `6e6c359` | 2026-12-31 |
| vectorworks-developer-sdk-reference | `7206e88` | 2026-12-30 |

## 取り込んだもの

### 2026-12-06（1 回目）

- **CI の完了待ち `scripts/ci-wait.sh`（土台 `scripts/ci-common.sh`）と回帰テスト**
  （homeskz #36 ほか）。リポジトリは `origin` から引くようにした。
- **dev プレリリースの片付けを、ブランチの削除ではなく PR のクローズで行う**（homeskz #78）。
  build.yml と同じ concurrency グループに入り、走っているビルドを止めてから消す。
- **SDK のキャッシュのキーに配布中の SDK の版を入れる**（CLI の `scripts/vw-sdk-cache-key.sh`）。
  `latest` の URL は中身が差し替わっても同じなので、固定のキーでは古い SDK を復元し続けていた。
- **stable の安全網が、concurrency で待機中（`pending` / `waiting`）の main のビルドも
  「走っている」と数える**（homeskz の stable-release-healthcheck.yml）。
- `.gitignore` に Claude Code の作業ディレクトリと `__pycache__/`。
- 規約 `CLAUDE.md`（他のリポジトリの規約のうち、テンプレートにも当てはまるもの）。

### 2027-01-01（2 回目）

- **pip で入れる検査のツールの版とハッシュを固定し、`--require-hashes` で照合する**
  （CLI #209。`tools/requirements.txt`。Dependabot の pip の対象にも加えた）。
- CodeQL の既定のセットアップへの移行（homeskz #249）・ライセンス・署名の説明は、本台帳とは別に
  既に取り込んである（#51・#45・#50）。
- SDK リファレンスの `Findings/` に、テンプレートのコードが依っている挙動（プラグインの読み込み・
  `.vwr`・アラート）を変える追記は無かった。
- 取り込まないもの: 図面・取り込み・CLI のツールに関する変更（プラグイン固有）。

## 残っているもの

大きく、互いに依存するので、上から順に 1 つずつ PR にする。**アップデータに触れるものは
実機確認が要る**（`src/` と同梱スクリプトは CI では動かせない）。

### A. アップデータの改良（実機確認が要る）

1. **起動時に更新を確認しない。** 確認はメニューコマンド（「アップデータを確認」）の入口だけで
   行う。再起動を SDK（`CloseAllFilesAndQuitVectorworks`）に頼めるのは、Vectorworks が完全に
   動いている最中だけであるため（homeskz M23 #108、`docs/development/auto-update/when-to-check.md`・
   `restart.md`）。テンプレートは現在 `plugin_module_main` から確認している。
2. **更新の後に「再起動」ボタンを出す**（homeskz #48）。
3. **GitHub を読むときはトークンを付ける**（`scripts/vw-token.{sh,ps1}`。認証なしは IP ごとに
   1 時間 60 回。homeskz M27 #115）。失敗したら HTTP の番号・curl の終了コード・API 制限が
   いつ戻るかを出す。
4. **アセット名を決め打ちにしない**（厳密な名前が無ければ拡張子で探し直す。名前を変えた瞬間に
   古いアップデータの経路が切れるのを防ぐ）。
5. **PowerShell のスクリプトを BOM 付きの UTF-8 にする**（homeskz #228）。Windows PowerShell 5.1 は
   BOM の無いファイルをシステムの ANSI コードページ（日本語の Windows なら Shift_JIS）で読むので、
   日本語の文字列が化け、構文エラーにもなる（homeskz の `vw-install.ps1` で実際に起きた）。
   `.editorconfig` の `[*.ps1]` を `charset = utf-8-bom` にし、`PSScriptAnalyzerSettings.psd1` の
   `PSUseBOMForUnicodeEncodedFile` の除外も外す。1 回目に未決としていた方針は、homeskz で
   BOM 付きに決まり、実機でも確認された。
6. dev の更新で別のブランチのビルドへ乗り換えられるようにする（homeskz #114。テンプレートには
   選択のダイアログがあるので、差分を確かめてから）。

### B. 配布の形（実機確認が要る・設計の変更を含む）

1. **配置をリリース側のインストーラへ移す**（`scripts/vw-install.{sh,ps1}`。zip の直下にあるもの
   をそのまま置く。同梱スクリプトは常にインストール済みの古い版が走るため。homeskz M22 #105・
   M22.1 #107）。アンインストーラ（`scripts/vw-uninstall.*`）も。消してよい相手を名指しで限定し、
   回帰テストで押さえる。`.ps1` は BOM 付きにする（A-5）。
2. **リリースを 1 つのプラグインにまとめ、stable と dev をタグで区別する**（homeskz #226。
   `scripts/dev-tag.sh`。push ごとに新しいタグ）。テンプレートの「共存できる 2 つのプラグイン」を
   改める変更なので、README の説明もまとめて直す。main のタグは、CLI の作り（直下の `VERSION` を
   基に `0.1.0-alpha.N` を付ける `scripts/main-tag.sh`。CLI #210）も比べて選ぶ。
3. **Vectorworks 2025 向けのビルドとアセット**（homeskz #222・#225）。
4. **`vw2026 install` のマニフェスト（`vw2026.json`）をリリースに置く**（CLI の
   `docs/registry.md`。homeskz #241 の `scripts/manifest/vw_manifest.py` が、公開の前に zip を CLI の
   規則で検査して書き出す）。CLI で入れたものは自前のアップデータが触らないようにし、CLI で更新する
   コマンドを案内する（homeskz #241・#244）。タグを再利用しない B-2 が前提。

### C. 殻と本体（ホットリロード。実機確認が要る・設計の変更）

アップデートに再起動を要らなくするため、VectorWorks が読み込む殻と、殻が自分で読み込む本体
（`.vwpayload`）に分ける（homeskz M21 #104、`src/Payload*`・`VW_SHELL_ID`）。境界は C の ABI。
B の後に行う。次の 2 つの修正も一緒に取り込む。

- 本体の一時的な複製は、同名のファイルを上書きせず、削除してから作る（homeskz #232。mac で署名の
  不一致により読み込めないことがある）。
- 本体の終了処理が触れる静的変数を、プロセスの終了時に破棄しない（homeskz #238 の
  `src/core/Immortal.h`。殻より先に破棄され、Vectorworks の終了時に異常終了する）。

### D. CI の構成

1. **`ci.yml` で lint・test・build を呼び出し、必須のチェックを集約の `result` 1 つにする**
   （homeskz・CLI とも）。**ルールセットの必須チェックの名前が変わるので、利用者がルールセットを
   `result` に切り替える必要がある**（変えないまま入れると PR がマージできなくなる）。
2. SDK 依存の clang-tidy の結果をキャッシュする（homeskz #111）。
3. PR の自動レビュー（`review.yml`。Claude の認証情報を secrets に要する）。費用を抑え、外部の
   コメントを読ませない改良（homeskz #242・CLI #218・#219）の後の版を使う。
