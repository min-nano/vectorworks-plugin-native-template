# テストとカバレッジ

アップデータ（`src/Updater.cpp`）のうち、SDK に依存しない純粋なロジック
（スクリプト出力のパース、コマンドラインのクォート、インストール先パスの導出）は
`src/UpdaterParse.h` に切り出してあります。これにより、Vectorworks SDK なしで
**どのプラットフォームでも**ユニットテストを実行できます。テスト本体は
`tests/`（`tests/UpdaterParseTests.cpp`）にあり、外部依存のない極小のテストハーネス
（`tests/TestFramework.h`）を使うため、テストフレームワークのダウンロードも不要です。
同梱スクリプトのバックエンド（`q-stable` / `q-dev` / `do-install`）も、ネットワーク
境界だけを差し替えて同じく SDK ／ネットワーク抜きにテストします — macOS 版
`scripts/vw-update.sh` は `tests/vw-update.test.sh`（bash＋`curl`/`plutil` スタブ）、
Windows 版 `scripts/vw-update.ps1` は `tests/vw-update.Tests.ps1`（PowerShell 7＋
`Invoke-GH`/`Invoke-WebRequest` スタブ）で、いずれも Linux ランナー上で動きます
（詳細は `tests/README.md`）。

ローカルでの実行（SDK 不要）:

```bash
cmake -S . -B build-tests -DVW_BUILD_PLUGIN=OFF -DVW_BUILD_TESTS=ON
cmake --build build-tests
ctest --test-dir build-tests --output-on-failure
```

サニタイザ（AddressSanitizer + UBSan）を有効にして回す（メモリ不正・未定義動作の検出）:

```bash
cmake -S . -B build-san -DVW_BUILD_PLUGIN=OFF -DVW_BUILD_TESTS=ON -DVW_ENABLE_SANITIZERS=ON
cmake --build build-san
ctest --test-dir build-san --output-on-failure
```

CI の `test` ジョブは常にこの設定でテストを回すため、リファクタが招くメモリ不正
（境界外アクセス・use-after-free・リーク）や、updater パーサが GitHub 側の仕様変更で
崩れた入力を誤処理するケースは、その場でビルドを赤にできます。予期しない外部入力に
対する耐性は `tests/UpdaterRobustnessTests.cpp` の擬似ファズ／敵対的入力テストが担い、
サニタイザがその番人になります（詳細は `tests/README.md`）。

ビルドオプション:

- `VW_BUILD_PLUGIN`（既定 `ON`）… プラグイン本体をビルドします（SDK が必要で、
  macOS / Windows のみ）。テストだけをビルドしたいときは `OFF` にします。
- `VW_BUILD_TESTS`（既定 `OFF`）… ユニットテストをビルドします。
- `VW_ENABLE_COVERAGE`（既定 `OFF`）… テストに gcov 用の計測を付けます（GCC / Clang）。
- `VW_ENABLE_SANITIZERS`（既定 `OFF`）… テストを ASan + UBSan
  （`-fsanitize=address,undefined -fno-sanitize-recover=all`）でビルド・実行します
  （GCC / Clang）。

## カバレッジレポート（GitHub Actions で内製）

`.github/workflows/test.yml` は、テストを Linux ランナー（SDK のダウンロード不要
なので高速）で実行する **`test` ジョブ**と、それに続く **`coverage` ジョブ**の 2 つに
分かれています。`test` の失敗はテスト自体の失敗を、`coverage` の失敗はレポート生成の
失敗を意味するので、原因を切り分けやすくしています。`coverage` ジョブは `test` の成功後
にのみ実行され、`gcovr` で **Cobertura 形式**のカバレッジレポートを生成します。

カバレッジの可視化は **GitHub Actions だけで完結**しており、GitHub Code Quality など
外部サービスには依存しません。レポートは次の 2 つの情報を **1 つの表**にまとめた
**1 つの PR コメント**として投稿され（2 回目以降は同じコメントを自動更新）、常に
ビルド成果物としても保存されます。

- **全体カバレッジ（`src/`）**… `gcovr` の集計（行・分岐・関数）。
- **差分カバレッジ**… `diff-cover` により、この PR が変更した行のみをベースブランチ
  （マージベース）と比較したカバレッジ。新しく追加・変更したコードがテストされて
  いるかがひと目で分かります。表の最終行に集計値だけを取り込みます（`diff-cover` の
  Markdown 出力はそのまま貼らず、JSON 出力から値を抽出）。

各行は絵文字で状態を色分けします（🟢 良好 / 🟡 注意 / 🔴 低 / ⚪ 参考）。しきい値は
行 🟢≥95% 🟡≥90%、関数 🟢100%、差分 🟢100% 🟡≥95%、分岐は参考扱い（⚪）で、
ワークフロー内の `THRESHOLDS` に一箇所でまとめており、変更できます。**🔴 が 1 つでも
あると `coverage` ジョブは失敗します**（表示だけでなく CI でしきい値を強制）。この
判定はすべてのイベントで走るため、`main` への push やフォーク PR（コメントはスキップ
されますが判定は有効）でも同様に適用されます。

コメントの投稿には `pull-requests: write` 権限が必要で、トークンが読み取り専用となる
フォーク PR ではスキップされます（レポートはアーティファクトとしては常に保存されます）。
`main` への push では比較対象の差分がないため、差分カバレッジとコメント投稿は行わず、
レポートの生成・アーティファクト保存・しきい値判定を行います。

チェックアウトは**浅い（shallow）まま**で、差分カバレッジに必要な履歴だけを都度取得
します。全ブランチの全履歴を取る `fetch-depth: 0` は使わず、**ベースブランチのみ**を
マージベースに届くまで段階的に deepen するので、CI 時間はリポジトリの履歴の長さでは
なく、その PR の分岐量に応じた分だけで済みます。

ローカルでは同じレポートを次のように再現できます（差分カバレッジはベースブランチを
指定）:

```bash
cmake -S . -B build -DVW_BUILD_PLUGIN=OFF -DVW_BUILD_TESTS=ON -DVW_ENABLE_COVERAGE=ON
cmake --build build
ctest --test-dir build --output-on-failure
gcovr --root . --filter 'src/.*' build --cobertura coverage.xml --txt --print-summary
# 差分カバレッジ（例: origin/main と比較）
diff-cover coverage.xml --compare-branch origin/main --markdown-report diff-cover.md
```
