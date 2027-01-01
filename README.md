# vectorworks-plugin-native-template

C++ SDK でネイティブな Vectorworks 2026 プラグインを作るためのテンプレートです。

ビルドシステム・CI・リリース／アップデートの仕組みまで揃った**最小構成の動く
プラグイン**が入っています。サンプルのプラグインはメニューコマンドを 2 つ追加します。
「起動した」ことを知らせるアラートダイアログを表示するものと、新しいビルドを確認するものです。

**macOS と Windows の両方**を、同じソースからビルドします（Vectorworks 2026 が対応
する 2 プラットフォーム）。

## クイックスタート

1. **テンプレートから自分のリポジトリを作ります。** GitHub のこのリポジトリの
   **Use this template** から作成し、手元へ clone します。
2. **識別子を自分のものへ置き換えます**（[docs/identifiers.md](docs/identifiers.md)）。

   ```sh
   python3 scripts/rename.py MyTool com.example.vectorworks.MyTool me/vectorworks-my-tool
   git commit -am "テンプレートの識別子を置き換える"
   ```

3. **Vectorworks 2026 SDK を取得してビルドします**（[docs/build.md](docs/build.md)。CMake 3.20+、
   macOS は Xcode、Windows は Visual Studio）。

   ```sh
   # Windows は -A x64 を付ける
   cmake -S . -B build -DVW_SDK_DIR=/path/to/2026-NNA-eng-mac-SDK
   cmake --build build --config Release
   # macOS: build/MyTool.vwlibrary / Windows: build/Release/MyTool.vlb と MyTool.vwr
   ```

4. **Vectorworks の `Plug-Ins` フォルダへ置き、起動して有効化します**（[docs/install.md](docs/install.md)）。
   CI が生成する配布物は未署名であるため、起動時の「開発元不明のプラグイン」の確認で有効化し、
   コマンドをワークスペースに追加します。外部へ配布する場合は署名を付与します（[docs/distribution.md](docs/distribution.md)）。

push すれば CI（[docs/ci.md](docs/ci.md)）が macOS と Windows でビルドし、リリースとプラグイン自身の
自動アップデート（[docs/auto-update.md](docs/auto-update.md)）まで動きます。

## 文書

| 文書 | 内容 |
| --- | --- |
| [docs/structure.md](docs/structure.md) | ファイルの構成と、共存できる 2 つのプラグイン（stable と dev） |
| [docs/identifiers.md](docs/identifiers.md) | プレースホルダー識別子と、一括で置き換える `scripts/rename.py` |
| [docs/build.md](docs/build.md) | ローカルでのビルド（macOS・Windows） |
| [docs/install.md](docs/install.md) | インストールと実行（未署名の配布物） |
| [docs/distribution.md](docs/distribution.md) | 配布するプラグインの署名（クレデンシャル・Developer ID・公証）と、署名を付与しない場合の動作 |
| [docs/testing.md](docs/testing.md) | テストとカバレッジ |
| [docs/ci.md](docs/ci.md) | 継続的インテグレーション（CI）と、CI の完了の待ち方 |
| [docs/lint.md](docs/lint.md) | コーディング規則の強制（Lint） |
| [docs/sdk-docs.md](docs/sdk-docs.md) | SDK ドキュメント（API 仕様） |
| [docs/auto-update.md](docs/auto-update.md) | 自動アップデート |
| [docs/upstream-sync.md](docs/upstream-sync.md) | 派生したプラグインから取り込んだ知見と、残っているものの台帳 |
| [CLAUDE.md](CLAUDE.md) | Claude Code で作業するときの規約 |

## ライセンス

[Apache License 2.0](LICENSE) です。著作権の表示は [NOTICE](NOTICE) に記載しています。
テンプレートから作成したプラグインは、LICENSE と NOTICE を残せば改変・再配布でき、
追加した部分には別のライセンスを選ぶこともできます（Apache License 2.0 の第 4 条）。
Vectorworks SDK は本リポジトリに含まれず、本ライセンスの対象外です（Vectorworks, Inc. の
条件で配布されている SDK を別途取得して使用します）。

