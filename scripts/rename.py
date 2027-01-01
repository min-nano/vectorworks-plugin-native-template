#!/usr/bin/env python3
"""テンプレートのプレースホルダー識別子を、自分のプラグインの識別子へ一括で置き換える。

使い方（テンプレートから作ったリポジトリの直下で、最初に 1 度だけ実行する）:

    python3 scripts/rename.py <名前> <バンドル ID> <owner/repo> [--category <カテゴリ>]
    python3 scripts/rename.py MyTool com.example.vectorworks.MyTool me/vectorworks-my-tool

置き換えるもの（README「プレースホルダー識別子」の表のすべて）:

- 出力名・.vwr の識別子・C++ の名前空間 `SamplePlugin` → `<名前>`（dev は `<名前>Dev`）
- バンドル ID `com.example.vectorworks.SamplePlugin(Dev)` → `<バンドル ID>`（dev は末尾に `Dev`）
- クラス `CExtMenuSample` / `CSampleMenu_EventSink` → `CExtMenu<名前>` / `C<名前>Menu_EventSink`
  （VCOM ユニバーサル名と、更新のコマンドのクラス `CExtMenuSampleUpdate` なども一緒に変わる）
- 拡張機能の UUID（メニューコマンドごとに stable / dev 各 1 個）→ 新しく生成した UUID
- メニューカテゴリ `Sample` / `Sample (Dev)` → `<カテゴリ>` / `<カテゴリ> (Dev)`（既定は `<名前>`）
- アップデータが見るリポジトリ（`VW_REPO` の既定値）→ `<owner/repo>`
- `resources/` の `SamplePlugin*.vwr` フォルダと `.vwstrings` の名前

なぜ: 置き換えは 7 種類・十数ファイルに渡り、UUID の再生成と UTF-16LE の `.vwstrings` の
扱いも要るため、手作業では漏れやすい。UUID はコマンドの同一性そのもので、テンプレートと
同じものを使うと、両方を入れた Vectorworks でどちらかのコマンドが登録されない。

注意: 一度きりの道具である。置き換えた後に再実行しても、置き換えるものが無いので何も
しない（`SamplePlugin` が残っていなければ終了コード 1 で知らせる）。テンプレートの台帳
（`docs/upstream-sync.md`）・ライセンスの文書・このスクリプトとそのテストは書き換えない。
"""

import argparse
import os
import re
import subprocess
import sys
import uuid

PLACEHOLDER = "SamplePlugin"
TEMPLATE_REPO = "min-nano/vectorworks-plugin-native-template"
TEMPLATE_BUNDLE = "com.example.vectorworks.SamplePlugin"

# 書き換えないファイル（テンプレートの来歴とライセンス、この道具そのもの）。
SKIP = {
	"LICENSE",
	"NOTICE",
	"docs/upstream-sync.md",
	"scripts/rename.py",
	"tests/rename.test.sh",
}

# アップデータと CI の待機が既定で見るリポジトリ。README などのテンプレートへのリンクは
# 変えない（テンプレートの説明として正しいため）。
REPO_FILES = {"scripts/vw-update.sh", "scripts/vw-update.ps1", "scripts/ci-common.sh"}

UUID_FILES = {"src/Extensions/ExtMenu.cpp", "src/Extensions/ExtUpdateMenu.cpp"}


def parse_args(argv):
	parser = argparse.ArgumentParser(description="テンプレートの識別子を一括で置き換える。")
	parser.add_argument("name", help="プラグインの名前（英字で始まる英数字。出力名・C++ の名前空間になる）")
	parser.add_argument("bundle_id", help="macOS のバンドル ID（例 com.example.vectorworks.MyTool）")
	parser.add_argument("repo", help="アップデータが見る GitHub のリポジトリ（owner/repo）")
	parser.add_argument("--category", help="メニューカテゴリ（既定は名前）")
	args = parser.parse_args(argv)
	if not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", args.name):
		parser.error("名前は英字で始まる英数字にする（C++ の識別子とファイル名に使うため）")
	if args.name.startswith(PLACEHOLDER):
		parser.error("名前を SamplePlugin で始めない（置き換えの済んだことが判別できなくなるため）")
	if not re.fullmatch(r"[A-Za-z0-9-]+(\.[A-Za-z0-9-]+)+", args.bundle_id):
		parser.error("バンドル ID は逆ドメイン形式にする（例 com.example.vectorworks.MyTool）")
	if not re.fullmatch(r"[A-Za-z0-9_.-]+/[A-Za-z0-9_.-]+", args.repo):
		parser.error("リポジトリは owner/repo の形にする")
	if args.category is None:
		args.category = args.name
	if '"' in args.category or "\\" in args.category:
		parser.error('カテゴリに " と \\ は使えない（.vwstrings の文字列に入るため）')
	return args


def tracked_files():
	out = subprocess.run(["git", "ls-files", "-z"], check=True, capture_output=True).stdout
	return [p for p in out.decode().split("\0") if p]


def replace_text(text, args):
	# 長いものから置き換える（短いものを先に置き換えると、長いものの一部が先に変わるため）。
	text = text.replace(TEMPLATE_BUNDLE + "Dev", args.bundle_id + "Dev")
	text = text.replace(TEMPLATE_BUNDLE, args.bundle_id)
	text = text.replace("CExtMenuSample", "CExtMenu" + args.name)
	text = text.replace("CSampleMenu", "C" + args.name + "Menu")
	return text.replace(PLACEHOLDER, args.name)


def replace_uuids(path, text):
	# `// UUID: <uuid>` の行と、その直後の IMPLEMENT_VWMenuExtension の 11 個の値を、同じ新しい
	# UUID で置き換える（コメントと値が食い違わないように、組で書き換える）。
	pattern = re.compile(
		r"// UUID: [0-9a-f-]{36}(?P<rest>[^\n]*\n(?:(?!/\*UUID\*/)[^\n]*\n)*?\s*/\*UUID\*/ )"
		r"0x[0-9a-f]{8}, 0x[0-9a-f]{4}, 0x[0-9a-f]{4}(?:, 0x[0-9a-f]{2}){8}"
	)

	def fresh(match):
		new = uuid.uuid4()
		b = new.bytes
		values = "0x{:08x}, 0x{:04x}, 0x{:04x}, ".format(
			int.from_bytes(b[0:4], "big"), int.from_bytes(b[4:6], "big"), int.from_bytes(b[6:8], "big")
		) + ", ".join("0x{:02x}".format(x) for x in b[8:16])
		return "// UUID: {}{}{}".format(new, match.group("rest"), values)

	text, count = pattern.subn(fresh, text)
	if count != 2:
		raise SystemExit("rename: {} の UUID が 2 つ見つからない（{} 個）".format(path, count))
	return text


def replace_category(text, args):
	text = text.replace('"category" = "Sample (Dev)";', '"category" = "{} (Dev)";'.format(args.category))
	return text.replace('"category" = "Sample";', '"category" = "{}";'.format(args.category))


def rewrite(path, args):
	with open(path, "rb") as f:
		data = f.read()
	if path.endswith(".vwstrings"):
		# UTF-16LE（BOM 付き・CRLF）のまま書き戻す（SDK の BuildVWR が読む形）。
		text = data.decode("utf-16-le")
		new = replace_category(replace_text(text, args), args)
		encoded = new.encode("utf-16-le")
	else:
		try:
			text = data.decode("utf-8")
		except UnicodeDecodeError:
			return False
		new = replace_text(text, args)
		if path in REPO_FILES:
			new = new.replace(TEMPLATE_REPO, args.repo)
		if path in UUID_FILES:
			new = replace_uuids(path, new)
		encoded = new.encode("utf-8")
	if encoded == data:
		return False
	with open(path, "wb") as f:
		f.write(encoded)
	return True


def rename_paths(files, args):
	# ファイルを先に、フォルダを後に改名する（フォルダを先に改名するとファイルのパスが変わるため）。
	moves = []
	for path in files:
		head, tail = os.path.split(path)
		if PLACEHOLDER in tail:
			moves.append((path, os.path.join(head, tail.replace(PLACEHOLDER, args.name))))
	dirs = set()
	for path in files:
		parent = os.path.dirname(path)
		while parent:
			dirs.add(parent)
			parent = os.path.dirname(parent)
	dirs = sorted(dirs, key=lambda d: d.count("/"), reverse=True)
	for path in dirs:
		head, tail = os.path.split(path)
		if PLACEHOLDER in tail:
			moves.append((path, os.path.join(head, tail.replace(PLACEHOLDER, args.name))))
	for src, dst in moves:
		subprocess.run(["git", "mv", src, dst], check=True)
	return moves


def main(argv):
	args = parse_args(argv)
	missing = sorted(p for p in UUID_FILES if not os.path.isfile(p))
	if missing:
		raise SystemExit("rename: リポジトリの直下で実行する（{} が無い）".format(missing[0]))
	files = [p for p in tracked_files() if p not in SKIP and os.path.isfile(p)]
	if not any(PLACEHOLDER in p for p in files) and not any(
		PLACEHOLDER.encode() in open(p, "rb").read() for p in files
	):
		print("rename: SamplePlugin が見つからない（置き換えは済んでいる）", file=sys.stderr)
		return 1
	changed = [p for p in files if rewrite(p, args)]
	moves = rename_paths(files, args)
	for path in changed:
		print("rewrote", path)
	for src, dst in moves:
		print("moved", src, "->", dst)
	return 0


if __name__ == "__main__":
	sys.exit(main(sys.argv[1:]))
