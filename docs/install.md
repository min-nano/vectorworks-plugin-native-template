# インストールと実行（未署名での利用）

テンプレートの CI が作る配布物は**未署名**（Apple Developer ID 署名なし、
Vectorworks 開発者クレデンシャルなし）です。本ページはその状態でインストールして実行する
手順です。署名とクレデンシャルを用意して配る場合は [docs/distribution.md](distribution.md)。

## macOS

インストールして実行するには:

1. **バンドルをローカルディスクに置きます**（iCloud Drive は不可 — iCloud が
   ダウンロード隔離フラグを付け直すことがあります）。置き場所は Vectorworks 2026
   のユーザフォルダ内の `Plug-Ins` ディレクトリです（Vectorworks ▸ 環境設定 ▸
   *ユーザフォルダ* から探せます）。`.vwr` リソースはバンドル内に含まれているので、
   `SamplePlugin.vwlibrary` フォルダだけで十分です。

2. Gatekeeper がダウンロードしたバンドルをブロックしないよう、**macOS の隔離フラグを
   解除します**:

   ```sh
   xattr -dr com.apple.quarantine SamplePlugin.vwlibrary
   ```

   CI ビルドは既に **アドホック署名済み**です（Apple Silicon がバイナリをロードする
   ために必須。無料であり、Developer ID 署名ではありません）。ローカルビルドの場合は
   リンカが自動でアドホック署名します。それでも macOS が「壊れている」と言う場合は、
   自分で署名し直してください:

   ```sh
   codesign --force --deep --sign - SamplePlugin.vwlibrary
   ```

3. **Vectorworks を起動します。** プラグインが未署名のため、Vectorworks 2026 は起動時
   に「不明／未署名のプラグイン」警告を表示し、既定で無効化することがあります。警告を
   了解してプラグインを有効化してください — 署名とクレデンシャルの無いプラグインでは
   想定どおりの挙動です。

4. **コマンドをワークスペースに追加します:** ツール ▸ ワークスペース ▸ 現在の
   ワークスペースを編集 ▸ *メニュー*。**Sample** カテゴリの中に **起動確認** コマンド
   があるので、メニューにドラッグしてください。実行するとアラートが表示されます。

## Windows

Gatekeeper もアドホック署名も無いぶん手順は簡単です:

1. **`SamplePlugin.vlb` と `SamplePlugin.vwr` を一緒に**、Vectorworks 2026 のユーザ
   フォルダ内の `Plug-Ins` ディレクトリに置きます（Vectorworks ▸ 環境設定 ▸ *ユーザ
   フォルダ* から探せます）。2 つは同名・同フォルダである必要があります。自動アップ
   デートも使うなら `SamplePlugin.commit` と `vw-update.ps1` も一緒に置きます（CI の
   `SamplePlugin.vlb.zip` にはこれらがすべて入っています）。

2. **Vectorworks を起動します。** プラグインが未署名のため、Vectorworks 2026 は起動時
   に「不明／未署名のプラグイン」警告を表示し、既定で無効化することがあります。警告を
   了解してプラグインを有効化してください — 署名とクレデンシャルの無いプラグインでは
   想定どおりの挙動です。

3. **コマンドをワークスペースに追加します**（macOS の手順 4 と同じ）。

Vectorworks 開発者クレデンシャルは、警告の出ないプラグインを配布する場合にのみ必要で、
ビルドや、有効化して実行することには不要です。用意の仕方と、macOS の Developer ID による
署名・公証は [docs/distribution.md](distribution.md) にあります。
