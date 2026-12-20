# 継続的インテグレーション（CI）

`.github/workflows/build.yml` がプラグインをビルドします。`main` は保護された
デフォルトブランチで、機能開発は必ず PR 上で行うため、ブランチを二重にビルドしない
ようトリガを分けています。

- **`main` への push**（マージ）は **stable** リリースをビルドして公開します。
- **PR** はそのブランチをビルドして **dev** プレリリースを公開します。

ワークフローの内容:

- **2 つのビルドジョブ**を持ちます。`build-mac`（`macos-15`・Apple Silicon、Xcode 16.2）と
  `build-windows`（`windows-latest`・Visual Studio 2022）で、両者は**並行**して走ります。
  それぞれが対応するプラットフォームの SDK をダウンロードします。
- SDK は一度だけダウンロードし、（トリミングした）SDK を**キャッシュ**するので、大きな
  zip は以降の実行で再ダウンロードされません。キャッシュのキーには**配布中の SDK の版**
  （`VW_SDK_URL` の ETag、無ければ Last-Modified）が入ります（`scripts/vw-sdk-cache-key.sh`）。
  URL は `latest` のまま中身が差し替わるので、固定のキーでは古い SDK を復元し続けるためです。
  同じ版を強制的に取り直すにはワークフロー内の `VW_SDK_CACHE_KEY`（キーの前半。各ジョブに
  1 つ）を変更します。
- 各ジョブが `SamplePlugin` と `SamplePluginDev` の**両方**をビルドし、コミットで刻印
  （`-DVW_BUILD_VERSION`）して成果物を確認・アップロードします（macOS はさらにアドホック
  署名）。PR ではエフェメラルなマージコミットではなく、PR の **head** コミット（あなたが
  push したもの）をビルドします。
- **ダウンロード可能なリリースを公開**し、アップデータが取得できる安定した URL を用意
  します。1 つのリリースに **macOS と Windows 両方のアセット**が入ります:
  - `main` はローリングな **`stable`** リリースを更新します
    （`SamplePlugin.vwlibrary.zip` + `SamplePlugin.vlb.zip`）。
  - PR はブランチごとの **`dev-<branch>`** プレリリースを更新します
    （`SamplePluginDev.vwlibrary.zip` + `SamplePluginDev.vlb.zip`。トークンで公開でき
    ないフォーク PR ではスキップされます）。

  リリースの公開は独立した **`release` ジョブ**が担当します。このジョブは 2 つのビルド
  ジョブ（`build-mac` と `build-windows`）が**両方**完了してから走り（`needs:
  [build-mac, build-windows]`）、両ジョブがアップロードした成果物をまとめてダウンロード
  し、**macOS と Windows 両方のアセットを 1 つのリリースに**添付して公開します。公開を
  ビルドから切り出したことで、どちらのプラットフォームも単独でリリースを作らなくなり、
  作成とアタッチが競合することがありません。どちらもローリング方式で、毎回タグを最新
  ビルドに貼り直します。**stable** の公開は GitHub API の長時間障害があってもリトライ
  します（stable リリースの取りこぼしは気づかれにくいため）。**dev** の公開はリトライ
  しません — dev ビルドはブランチ作業中にしか使わないので、一時的なエラーが出たら
  ジョブを再実行すれば十分です。

`.github/workflows/cleanup-dev-release.yml` は、**PR が閉じられたとき**（マージの有無を
問わず）にその `dev-<branch>` プレリリース（とタグ）を削除し、dev ビルドが溜まらない
ようにします。プレリリースは PR があるから公開されるものなので、PR が閉じた時点で不要に
なります（ブランチの削除を契機にすると、マージ後にブランチを残したときに取り残されます）。
`build.yml` と同じ concurrency グループに入り、そのブランチで走っているビルドを止めてから
削除します。消すのはプレリリースだけで、同名の正式リリースには触れません。

`.github/workflows/stable-release-healthcheck.yml` はスケジュール（6 時間ごと）で
安全網として実行されます。公開済みの `stable` リリースが `main` の先頭からずれている
場合 — つまり stable の公開を取りこぼした場合 — `main` で `build.yml` を再ディスパッチ
して再ビルド・再公開します。スケジュールで起動するワークフローは
デフォルトブランチから実行されるため、`main` にマージされて初めて有効になります。

## CodeQL（既定のセットアップ）

CodeQL はワークフローを持たず、リポジトリ設定の**既定のセットアップ**（Settings →
Code security → CodeQL analysis → Default）で走らせます。言語の検出・クエリの更新・
スケジュールを GitHub に任せ、ワークフローと固定した Action の版を保守しないためです。
C/C++ はビルドをせずに解析される（build-mode: none）ので、SDK の無い Linux のランナーでも
SDK に依存するソースまで対象になります。テンプレートからプラグインを作ったら、その
リポジトリでも既定のセットアップを有効にしてください。

既定のセットアップを有効にしている間は、ワークフローから送られた CodeQL の結果を
受け付けないので、`codeql.yml` を書き戻さないでください。ルールセットの
「Require code scanning results」で CodeQL を求めている場合、既定のセットアップを
有効にする前から開いていた PR は、次の push で既定のセットアップの解析が走るまで結果待ちで
マージできません。

## CI の完了を待つ（`scripts/ci-wait.sh`）

PR・ブランチ・コミットの CI（チェック）が全部終わった瞬間に exit するクライアントです。
Claude Code からは**必ずバックグラウンドで実行**し、その終了通知を完了の合図にします
（`sleep` や手書きの待機ループで待たない。締切もウォッチドッグも無いため、API が固まると
「CI は終わっているのに気付かない」状態になります）。

```sh
scripts/ci-wait.sh --pr 12      # PR の head（新しい push が入ったら追随する）
scripts/ci-wait.sh --ref main   # ブランチ / タグ
scripts/ci-wait.sh              # いま checkout しているブランチ
# 最終行: ci-wait: done (conclusion=<結果> exit=<終了コード>)
```

`success` 以外は exit 1 です。`timed-out-waiting` / `api-error` は待機側が見届けられ
なかったことを表し、CI の失敗ではありません。リポジトリは `origin` から引くので、テンプ
レートから作ったリポジトリでも書き換えずに使えます（`VW_REPO` で上書き可）。トークンは
`GH_TOKEN` / `GITHUB_TOKEN`、無ければ `gh auth token` を使います。待機の土台
（`scripts/ci-common.sh`）は「どんな異常でも必ず有限時間で exit する」ことを
`tests/ci-wait.test.sh` で回帰テストしています。
