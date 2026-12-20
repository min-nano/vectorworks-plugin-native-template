# 配布に要る署名とクレデンシャル

テンプレートの CI が作る配布物は、**Vectorworks 開発者クレデンシャルも Apple Developer ID の
署名も持たない**状態です（[docs/install.md](install.md)）。ビルドと、自分や配布先の利用者が
起動時の確認で有効化して使うことには、どちらも要りません。テンプレートから作ったプラグインを
外部へ配る場合に、次の 2 つを用意するかを判断します。両者は別のもので、一方を用意しても
他方の確認は消えません。

| | 用意しない場合 | 用意する場合 | 発行元 |
| --- | --- | --- | --- |
| Vectorworks 開発者クレデンシャル | 起動時に「開発元不明のプラグイン」の確認が表示され、既定で無効化される。利用者が有効化すれば使える | 開発元が表示され、確認の対象から外れる | Vectorworks（パートナープログラム） |
| Apple Developer ID の署名と公証（macOS） | ダウンロードした zip から展開したバンドルは Gatekeeper に止められることがあり、利用者が隔離フラグを解除する（`xattr`） | 公証済みのバンドルは、隔離フラグを解除しなくても Gatekeeper に止められない（Vectorworks での読み込みは未確認。下記） | Apple（Apple Developer Program） |

Windows には Gatekeeper に当たる確認が無く、Authenticode の署名は「開発元不明」の確認に影響
しません（SDK リファレンス
[Findings「Plug-in Modules」の「開発元」とは何か](https://github.com/min-nano/vectorworks-developer-sdk-reference/blob/main/Findings/Plug-in%20Modules.md#開発元とは何かバイナリ根拠)）。

## Vectorworks 開発者クレデンシャル

Vectorworks 2026 は、SDK のプラグインと暗号化したスクリプトのプラグインに、開発元を示す
クレデンシャルのファイルを求めます。手順の真実は Vectorworks の文書
[Plugin Credentials](https://github.com/Vectorworks/developer-scripting/blob/main/Common/Tasks/Info/PluginCredentials.md)
です。要点は次の通りです。

- 開発元の情報（名前・連絡先）と、対象とするプラグインのファイル名（拡張子なし）の一覧を
  JSON で記述し、Vectorworks の開発者サポートへ送付します。Vectorworks がクレデンシャルの
  ファイル（`Credentials` で始まる名前）を発行します。
- クレデンシャルのファイルはプラグインと同じフォルダに配置します。
- Vectorworks の版ごとに新しいクレデンシャルが必要です。

テンプレートから作ったプラグインでは、stable と dev の 2 つが別の出力名を持ちます
（[docs/structure.md](structure.md)。既定では `SamplePlugin` / `SamplePluginDev`）。dev も
配る場合は、一覧に両方の名前を記述します。配布物（CI の zip・自動アップデート）にクレデンシャルの
ファイルを含める処理はテンプレートにありません。

利用者が有効化した記録は、プラグインのフルパスで残ります（SDK リファレンス
[Findings「Plug-in Modules」の「開発元不明のプラグイン」のダイアログ](https://github.com/min-nano/vectorworks-developer-sdk-reference/blob/main/Findings/Plug-in%20Modules.md#開発元不明のプラグインのダイアログ有効化はフルパスで覚え出るのは無効があるときと約-24-時間おきwindowsmacos)）。
クレデンシャルを用意しない場合も、同じ場所で入れ替える限り、更新のたびに有効化し直す必要は
ありません。

## macOS の署名と公証

macOS で配る場合の署名は 3 段階あります。

- **アドホック署名**（`codesign --sign -`）: 証明書を使わない署名です。Apple Silicon がバイナリを
  読み込むために必要で、テンプレートの CI（`build.yml`）とアップデータ（`scripts/vw-update.sh`）は
  これを付けます。配布元を証明しないため、Gatekeeper はダウンロードしたものを止めることが
  あります。
- **Developer ID による署名**: [Apple Developer Program](https://developer.apple.com/programs/)
  の登録者に発行される [Developer ID](https://developer.apple.com/developer-id/) の証明書で
  署名します。配布元を証明します。
- **公証（notarization）**: Developer ID で署名したものを Apple へ送り、検査を受けます。
  公証の結果をバンドルに添付（staple）すると、隔離フラグが付いたままでも Gatekeeper が
  通します（Apple の
  [Notarizing macOS software before distribution](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)）。

Developer ID の署名と公証を導入する場合は、テンプレートの次の箇所を変更します。

- `build.yml` の「Ad-hoc code-sign the bundles」を Developer ID の署名と公証に置き換えます
  （証明書と公証の資格情報は GitHub の Secrets に保持します）。
- `scripts/vw-update.sh` は展開したバンドルの隔離フラグを解除し、アドホック署名で署名し直します。
  これは Developer ID の署名を上書きするため、署名し直す処理を外します。

テンプレートは Developer ID の署名と公証を実機で確認していません。導入した場合は、ダウンロード
した zip から展開したバンドルを、隔離フラグを解除せずに Vectorworks が読み込むことを確認します。
