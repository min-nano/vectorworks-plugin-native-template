# ローカルでのビルド

CMake 3.20+ と、対象プラットフォームの **Vectorworks 2026 SDK** が必要です。SDK は
`VW_SDK_DIR` を **`SDKLib` を含むフォルダ**に向けて渡します（`-DVW_SDK_DIR=...` また
は環境変数）。

## macOS

Xcode（Vectorworks 2026 は公式に **Xcode 16.2** を対象）と **mac SDK** が必要です。

1. SDK をダウンロードして展開します:
   <https://release.vectorworks.net/latest/Vectorworks/2026-NNA-eng-mac-SDK.zip>
   （約 800 MB）。展開すると `SDKLib/` を含むフォルダができます。

2. コンフィグとビルド:

   ```sh
   cmake -S . -B build -DVW_SDK_DIR=/path/to/2026-NNA-eng-mac-SDK
   cmake --build build --config Release
   ```

   成果物は `build/SamplePlugin.vwlibrary` です。

既定では Apple Silicon（`arm64`）向けにビルドします。ユニバーサルバイナリにするには:

```sh
cmake -S . -B build -DVW_SDK_DIR=/path/to/sdk \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
```

### 手元のビルド（プリセット `vw2026`）

macOS の手元では、プリセット `vw2026`（Vectorworks の版）でビルドできます。共通の設定は、
コミットしてある `CMakePresets.json` の隠しプリセット `vw2026-base` にあります（ビルド先
`build-vw2026/`・`RelWithDebInfo`・生成器 `Unix Makefiles`）。各自の Mac に固有のもの——SDK の
場所と並列数——だけを、コミットしない `CMakeUserPresets.json`（リポジトリ直下。`.gitignore`
済み）に書いて継ぎます。Claude のシェルでも、人のターミナルや IDE でも同じ設定になります。

```json
{
  "version": 2,
  "configurePresets": [
    {
      "name": "vw2026",
      "inherits": "vw2026-base",
      "cacheVariables": { "VW_SDK_DIR": "/Users/<you>/vw-sdk/2026-NNA-eng-mac-SDK" }
    }
  ],
  "buildPresets": [
    { "name": "vw2026", "inherits": "vw2026-base", "configurePreset": "vw2026", "jobs": 4 }
  ]
}
```

```sh
cmake --preset vw2026 && cmake --build --preset vw2026
```

成果物は `build-vw2026/SamplePlugin.vwlibrary` です（上の `build/` ではありません）。

- **macOS 用の例です。** Windows は Visual Studio の生成器を使い、`HOME` も無いので、
  このプリセットは使いません（下の Windows の手順のとおり）。
- **`VW_SDK_DIR` は各自の環境に書き換え、リポジトリの外の絶対パスにします**（`$env{HOME}/...`
  でもよい）。`.worktreeinclude` で Claude Code の worktree へ写るのはこのファイルだけで、
  リポジトリの中の SDK は写らないためです。環境変数 `VW_SDK_DIR` を使っているなら、
  `cacheVariables` ごと省けばそちらが使われます（書くと環境変数より優先されます）。
  SDK を同じ場所に置けば、他のプラグインのリポジトリとも 1 つの SDK を共有できます。
- **`jobs` はマシンに合わせます**（目安はコア数）。
- **`RelWithDebInfo`** は、Vectorworks が落ちたとき lldb で場所を追えるようにデバッグ情報を
  付けたものです。CI の `Release` とは最適化の段（`-O2` / `-O3`）とデバッグ情報が違います
  （`NDEBUG` はどちらでも定義されます）。最適化の違いで出方の変わる不具合は再現しないことが
  あるので、そのときは `-DCMAKE_BUILD_TYPE=Release` で作り直します。
- プリセットはスキーマの `version: 2` なので、CMake 3.20 で足ります。

## Windows

Visual Studio 2022（v143 ツールセット、x64）と **win SDK** が必要です。

1. SDK をダウンロードして展開します:
   <https://release.vectorworks.net/latest/Vectorworks/2026-NNA-eng-win-SDK.zip>
   展開すると `SDKLib/` を含むフォルダができます。

2. コンフィグとビルド（既定の Visual Studio ジェネレータを使います）:

   ```pwsh
   cmake -S . -B build -A x64 -DVW_SDK_DIR=C:/path/to/2026-NNA-eng-win-SDK
   cmake --build build --config Release
   ```

   成果物は `build/Release/SamplePlugin.vlb`（DLL）と、その隣の
   `build/Release/SamplePlugin.vwr`（リソース）です。ビルドスタンプの
   `SamplePlugin.commit` と更新スクリプト `vw-update.ps1` も同じ場所に出力されます。

macOS の `.vwlibrary` バンドルと違い、Windows のプラグインは `<name>.vlb` 本体と
同名の `<name>.vwr` を**同じフォルダに一緒に**置く必要があります（`.commit` と
`vw-update.ps1` も同梱すると自動アップデートが機能します）。

> **アーキテクチャは x64 のみ（ARM も x64 でカバー）**
> Vectorworks の Windows 版は x64 アプリで、SDK も **x64 ライブラリのみ**を同梱して
> います（`LibWin` に ARM64 版はありません）。プラグイン DLL はホストプロセスと同じ
> アーキテクチャでないとロードされないため、ビルド対象は **x64 一択**です（`-A x64`）。
> これは **Windows on ARM でもそのまま動きます** — その環境では x64 版 Vectorworks が
> OS の x64 エミュレーション上で動作し、この x64 プラグインをそのまま読み込みます
> （ネイティブ ARM64 プラグインはエミュレート中の x64 ホストにロードできず、そもそも
> リンクもできません）。したがって ARM 向けの別ビルドは不要です。macOS 側で
> `arm64`／ユニバーサルにできるのは、Vectorworks Mac がネイティブ Apple Silicon
> アプリだからです。
