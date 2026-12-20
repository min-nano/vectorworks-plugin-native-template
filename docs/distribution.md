# 配布するプラグインの署名

テンプレートから作ったプラグインを配布する場合は、**Vectorworks 開発者クレデンシャル**と、macOS
では **Apple Developer ID による署名と公証**を付けます。どちらも、利用者が「誰が作り、配布の途中で
改変されていないか」を確かめるためのものです。両者は別のもので、一方を付けても他方の確認は
省略されません。

テンプレートの CI が作る配布物は、どちらも付けていません。これは開発中の確認と、配布先を限った
利用のための妥協です（末尾の「署名を付さない場合の動作」）。

## Vectorworks 開発者クレデンシャル

Vectorworks 2026 は、SDK のプラグインと暗号化したスクリプトのプラグインに、開発元を示す
クレデンシャルのファイルを求めます。手順の真実は Vectorworks の文書
[Plugin Credentials](https://github.com/Vectorworks/developer-scripting/blob/main/Common/Tasks/Info/PluginCredentials.md)
です。要点は次の通りです。

1. 開発元の情報（名前・連絡先）と、対象とするプラグインのファイル名（拡張子なし）の一覧を
   JSON で記述し、Vectorworks の開発者サポートへ送付します。Vectorworks のパートナープログラムの
   一環として、クレデンシャルのファイル（`Credentials` で始まる名前）が発行されます。
2. クレデンシャルのファイルを、プラグインと同じフォルダに配置して配布します。
3. Vectorworks の版ごとに、新しいクレデンシャルの発行を受けます。

クレデンシャルの付いたプラグインは、起動時の「開発元不明のプラグイン」の確認の対象にならず、
開発元はプラグインマネージャ（Plug-in Manager）の Developers の一覧に表示されます。

テンプレートから作ったプラグインでは、stable と dev の 2 つが別の出力名を持ちます
（[docs/structure.md](structure.md)。既定では `SamplePlugin` / `SamplePluginDev`）。dev も
配る場合は、JSON の一覧に両方の名前を記述します。テンプレートには、クレデンシャルのファイルを
配布物（CI の zip・自動アップデート）に含める処理がありません。導入する場合は CI の梱包と
アップデータ（`scripts/vw-update.*`）に追加します。

## macOS: Developer ID による署名と公証

1. [Apple Developer Program](https://developer.apple.com/programs/) に登録し、
   [Developer ID](https://developer.apple.com/developer-id/) の証明書（Developer ID Application）の
   発行を受けます。
2. その証明書で、バンドル（`.vwlibrary`）に `codesign` で署名します。
3. 署名したものを Apple へ送って公証（notarization）を受け、その結果をバンドルに添付（staple）
   します。手順は Apple の
   [Notarizing macOS software before distribution](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)
   にあります。

公証を受けたバンドルは、ダウンロードしたものであっても Gatekeeper が通すため、利用者が隔離フラグを
解除する必要がありません。

テンプレートに導入する場合は、次の箇所を変更します。

- `build.yml` の「Ad-hoc code-sign the bundles」を、Developer ID による署名と公証に置き換えます。
  証明書と公証の資格情報は GitHub の Secrets に保持します。
- `scripts/vw-update.sh` は、展開したバンドルの隔離フラグを解除し、アドホック署名で署名し直します。
  これは Developer ID の署名を上書きし、macOS の検証も迂回するため、両方の処理を外します。

テンプレートは Developer ID による署名と公証を実機で確認していません。導入した場合は、ダウンロード
した zip から展開したバンドルを、隔離フラグを解除せずに Vectorworks が読み込むことを確認します。

Windows には Gatekeeper に当たる確認がありません。Windows のコード署名（Authenticode）は
Vectorworks のクレデンシャルとは別のもので、「開発元不明のプラグイン」の確認の対象から外すのは
クレデンシャルです。

## 署名を付さない場合の動作

テンプレートの CI が作る配布物は、クレデンシャルも Developer ID による署名も持ちません。macOS の
バンドルには、Apple Silicon がバイナリを読み込むために必要な**アドホック署名**（証明書を使わない
署名。`codesign --sign -`）のみを付けています。アドホック署名は配布元を証明しません。

- **Vectorworks**: 起動時に「開発元不明のプラグイン」の確認が表示され、プラグインは既定で
  無効化されます。利用者が確認の上で有効化すると使えます。
- **macOS**: ダウンロードした zip から展開したバンドルは、Gatekeeper に止められることがあります。
  利用者が隔離フラグを解除する（`xattr -dr com.apple.quarantine`）と読み込まれます。

いずれも、利用者が配布元を確かめずにプラグインを信頼することになります。隔離フラグの解除は、
macOS がダウンロードしたコードに対して行う検証を省略する操作です。未署名の配布物は、配布元を
直接確かめられる範囲（開発中の確認や、組織内での利用など）に限ります。未署名の配布物を
インストールする手順は [docs/install.md](install.md) にあります。
