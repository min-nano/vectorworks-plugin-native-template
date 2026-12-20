# 配布するプラグインの署名

テンプレートから作成したプラグインを配布する場合は、**Vectorworks 開発者クレデンシャル**と、
macOS では **Apple Developer ID による署名および公証**を付与します。いずれも、作成者の証明および
改竄の防止を目的とするものです。両者は独立した仕組みであり、一方を付与しても他方の検証は
省略されません。

テンプレートの CI が生成する配布物には、いずれも付与していません。これは開発中の動作確認と、
配布先を限定した利用のための暫定的な措置です（末尾の「署名を付与しない場合の動作」を参照）。

## Vectorworks 開発者クレデンシャル

Vectorworks 2026 は、SDK のプラグインおよび暗号化したスクリプトのプラグインに対し、開発元を
示すクレデンシャルのファイルを要求します。手順の詳細は Vectorworks の公式文書
[Plugin Credentials](https://github.com/Vectorworks/developer-scripting/blob/main/Common/Tasks/Info/PluginCredentials.md)
に記載されています。概要は次の通りです。

1. 開発元の情報（名称・連絡先）と、対象とするプラグインのファイル名（拡張子を除く）の一覧を
   JSON 形式で記述し、Vectorworks の開発者サポートへ提出します。Vectorworks のパートナー
   プログラムの一環として、クレデンシャルのファイル（名称が `Credentials` で始まるもの）が
   発行されます。
2. クレデンシャルのファイルを、プラグインと同一のフォルダに配置して配布します。
3. Vectorworks の版ごとに、新たなクレデンシャルの発行を受けます。

クレデンシャルを付与したプラグインは、起動時の「開発元不明のプラグイン」の確認の対象外となり、
開発元はプラグインマネージャ（Plug-in Manager）の Developers の一覧に表示されます。

テンプレートから作成したプラグインは、stable と dev の 2 種類で出力名が異なります
（[docs/structure.md](structure.md)。既定値は `SamplePlugin` / `SamplePluginDev`）。dev も
配布する場合は、JSON の一覧に両方の名称を記述します。テンプレートには、クレデンシャルの
ファイルを配布物（CI の zip・自動更新）に同梱する処理がありません。導入する場合は、CI の
梱包処理とアップデータ（`scripts/vw-update.*`）に追加します。

## macOS: Developer ID による署名および公証

1. [Apple Developer Program](https://developer.apple.com/programs/) に登録し、
   [Developer ID](https://developer.apple.com/developer-id/) の証明書（Developer ID Application）の
   発行を受けます。
2. 当該証明書を用いて、バンドル（`.vwlibrary`）に `codesign` で署名します。
3. 署名済みのバンドルを Apple へ提出して公証（notarization）を受け、その結果をバンドルに添付
   （staple）します。手順は Apple の公式文書
   [Notarizing macOS software before distribution](https://developer.apple.com/documentation/security/notarizing-macos-software-before-distribution)
   に記載されています。

公証済みのバンドルは、ダウンロードしたものであっても Gatekeeper の検証を通過するため、利用者が
隔離属性を解除する必要はありません。

テンプレートに導入する場合は、次の箇所を変更します。

- `build.yml` の「Ad-hoc code-sign the bundles」を、Developer ID による署名および公証の処理に
  置換します。証明書と公証用の認証情報は、GitHub の Secrets に保管します。
- `scripts/vw-update.sh` は、展開したバンドルの隔離属性を解除し、アドホック署名で再署名します。
  この処理は Developer ID による署名を上書きし、macOS の検証も回避するため、両方の処理を削除します。

テンプレートでは、Developer ID による署名および公証を実機で検証していません。導入した場合は、
ダウンロードした zip から展開したバンドルを、隔離属性を解除せずに Vectorworks が読み込むことを
確認します。

Windows には Gatekeeper に相当する検証はありません。Windows のコード署名（Authenticode）は
Vectorworks のクレデンシャルとは別の仕組みであり、「開発元不明のプラグイン」の確認の対象外と
なるにはクレデンシャルが必要です。

## 署名を付与しない場合の動作

テンプレートの CI が生成する配布物は、クレデンシャルも Developer ID による署名も保持しません。
macOS のバンドルには、Apple Silicon がバイナリを読み込むために必要な**アドホック署名**（証明書を
用いない署名。`codesign --sign -`）のみを付与しています。アドホック署名は作成者を証明しません。

- **Vectorworks**: 起動時に「開発元不明のプラグイン」の確認が表示され、プラグインは既定で
  無効化されます。利用者が確認の上で有効化すると使用できます。
- **macOS**: ダウンロードした zip から展開したバンドルは、Gatekeeper により実行を阻止される
  場合があります。利用者が隔離属性を解除する（`xattr -dr com.apple.quarantine`）と読み込まれます。

いずれの場合も、利用者は作成者を確認しないままプラグインを信頼することになります。隔離属性の
解除は、macOS がダウンロードしたコードに対して行う検証を省略する操作です。未署名の配布物の
利用は、作成者を直接確認できる範囲（開発中の動作確認や、組織内での利用など）に限定します。
未署名の配布物のインストール手順は [docs/install.md](install.md) に記載しています。
