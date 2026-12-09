# CLAUDE.md

このファイルは Claude Code（claude.ai/code）がこのリポジトリで作業するときの規約です。
**この指示は既定の挙動より優先されます。** テンプレートから作ったプラグインでも、そのまま
（プラグイン固有の節を足して）使えるように書いています。

## このリポジトリについて

C++ SDK でネイティブな Vectorworks 2026 プラグインを作るための**テンプレート**です。ビルド・
CI・リリース・自動アップデートまで揃った最小構成のプラグイン（メニューコマンド 1 つ）が
入っています。全体の説明は `README.md`（入口）と `docs/`（話題ごとのページ）。

**実際に開発しているプラグインのリポジトリの知見を、定期的にここへ取り込みます。** 確認した
範囲・取り込んだもの・残っているものは `docs/upstream-sync.md`（台帳）にあり、取り込むたびに
同じ PR で更新します。

## 新しく分かったことの置き場所

- **Vectorworks SDK の挙動**（実機でしか判明しない落とし穴・SDK に無い／機能しない API）→
  [SDK リファレンス](https://github.com/min-nano/vectorworks-developer-sdk-reference)の
  `Findings/`。ここには書かない。
- **テンプレート固有のこと**（ビルド・CI・アップデータの設計判断）→ `docs/` と
  コードのコメント（**なぜ**を書く）。
- **SDK の調査はリファレンス側で行う。** 「この API は SDK にあるか・どう振る舞うか」が
  分からないまま実装に入らない。リファレンスで issue を立て、`Findings/` に反映されてから
  その知見を根拠に実装する。

## 守ること

1. **stable と dev の 2 つのプラグインが共存できることを崩さない。** 出力名・`.vwr` 識別子・
   VCOM ユニバーサル名・拡張機能 UUID は `VW_DEV_BUILD`（`src/BuildConfig.h`）で切り替わる。
   **ユニバーサル名と UUID は付け替えない**（ワークスペースからコマンドが消える）。
2. **SDK に依存しないロジックは SDK 非依存のまま保つ。** アップデータの判断
   （`src/UpdaterFlow.cpp`・`UpdaterParse.h`・`UpdaterHost.h`）は SDK を include せず、
   `tests/` の無 SDK の単体テストと clang-tidy（lint.yml）で検査する。SDK を呼ぶのは
   `src/Updater.cpp` などの薄い層だけ。
3. **SDK のコールバック（`plugin_module_main` / `DoInterface`）へ例外を漏らさない。**
4. **整形と検査は設定ファイルが唯一の真実。** `.clang-format` / `.clang-tidy`（警告はエラー）/
   `.cmake-format.yaml` / `.yamllint.yaml` / `PSScriptAnalyzerSettings.psd1` / `.editorconfig`。
   手で例外を作らない。push の前に `scripts/lint.sh`（必要なら `--fix`）を通す（CI と同じ検査）。
5. **GitHub Actions は commit SHA で固定する**（Dependabot が更新する）。

## PR とマージ

- PR は作ってよい。**下書き（draft）で作る**のは実機確認が要るもの——`src/`（プラグインの
  コード）・同梱スクリプト（`scripts/vw-update.*`）など、CI では動かせないものを含む PR。
- **実機でしか確かめられない変更は、利用者が実機で「確認できた」と言うまでマージしない。**
  CI が通ることは実機確認の代わりにならない。
- CI・文書・設定・SDK に依らないテストだけの変更は、CI が通ればマージしてよい。
- コミットメッセージには Claude セッションの URL を入れる。

## CI の完了を待つ

**待機は `scripts/ci-wait.sh` を `run_in_background: true` で投げて行う。** 完了した瞬間に
exit するので、その終了通知が完了の合図になる（クラウドのセッションで PR を購読していれば、
その通知を合図にしてもよい）。

- **`sleep` で待たない。待機ループをその場で手書きしない。** どちらも「CI は終わっているのに
  気付かない」事故を起こす（締切もウォッチドッグも持たないため）。
- 最終行 `ci-wait: done (conclusion=… exit=…)` を読む。`success` でも並んだチェック名を確かめる。
  `timed-out-waiting` / `api-error` は待機側の問題で、CI の失敗ではない。
- `build.yml` に一時的な調査ステップを挿さない（dev プレリリースとして公開される）。
