#!/usr/bin/env bash
#
#	rename.test.sh
#
#	scripts/rename.py（テンプレートの識別子の一括置き換え）のテスト。リポジトリを一時
#	フォルダへ複製し、そこで置き換えて、テンプレートの識別子が 1 つも残らないこと・UUID が
#	新しくなること・.vwstrings が UTF-16LE のまま書き換わること・2 度目は何もしないことを
#	確かめる。SDK もネットワークも使わない。
#
#	なぜ: 置き換えの漏れは、ビルドが通っても実機で初めて分かる（テンプレートと同じ UUID や
#	ユニバーサル名が残ると、両方を入れた Vectorworks でどちらかのコマンドが消える）。

set -uo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

REQUIRE_TOOLS="${VW_REQUIRE_SCRIPT_TESTS:-}"
case "$REQUIRE_TOOLS" in
	'' | 0 | off | OFF | false | FALSE | no | NO) REQUIRE_TOOLS="" ;;
esac

skip_or_fail() {
	if [ -n "$REQUIRE_TOOLS" ]; then
		echo "ERROR rename.test.sh: $1 (VW_REQUIRE_SCRIPT_TESTS is set, refusing to skip)." >&2
		exit 1
	fi
	echo "SKIP rename.test.sh: $1."
	exit 0
}

for tool in python3 git iconv; do
	if ! command -v "$tool" >/dev/null 2>&1; then
		skip_or_fail "'$tool' not found"
	fi
done

FAILURES=0
CHECKS=0
# ok <説明> <直前のコマンドの終了コード>
ok() {
	CHECKS=$((CHECKS + 1))
	if [ "$2" -ne 0 ]; then
		echo "FAIL: $1" >&2
		FAILURES=$((FAILURES + 1))
	fi
}

# check <説明> <コマンド…> — コマンドを実行して、その成否を数える。
check() {
	local description="$1"
	shift
	"$@"
	ok "$description" $?
}

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

# 作業中の変更（まだコミットしていない rename.py など）も含めて複製する。
git -C "$REPO_ROOT" ls-files -z --cached --others --exclude-standard |
	(cd "$REPO_ROOT" && xargs -0 tar -cf -) | (mkdir -p "$WORK/repo" && tar -C "$WORK/repo" -xf -)
cd "$WORK/repo" || exit 1
git init -q . && git add -A && git -c user.name=t -c user.email=t@example.com commit -qm init

old_uuids="$(grep -ho 'UUID: [0-9a-f-]*' src/Extensions/Ext*Menu.cpp | sort)"

python3 scripts/rename.py MyTool com.example.vectorworks.MyTool me/vectorworks-my-tool \
	--category "My Tool" >"$WORK/out" 2>&1
ok "rename exits 0 ($(cat "$WORK/out"))" $?

leftover="$(git ls-files -z | grep -zv -e '^LICENSE$' -e '^NOTICE$' -e '^docs/upstream-sync.md$' \
	-e '^scripts/rename.py$' -e '^tests/rename.test.sh$' |
	xargs -0 grep -lE 'SamplePlugin|com\.example\.vectorworks\.Sample|CExtMenuSample|CSampleMenu' 2>/dev/null)"
check "no template identifier is left (found in: $leftover)" [ -z "$leftover" ]

check "stable resources are renamed" [ -f resources/MyTool.vwr/Strings/MyTool.vwstrings ]
check "dev resources are renamed" [ -f resources/MyToolDev.vwr/Strings/MyToolDev.vwstrings ]
check "old resources are gone" [ ! -e resources/SamplePlugin.vwr ]

stable_strings="$(iconv -f UTF-16LE -t UTF-8 resources/MyTool.vwr/Strings/MyTool.vwstrings)"
dev_strings="$(iconv -f UTF-16LE -t UTF-8 resources/MyToolDev.vwr/Strings/MyToolDev.vwstrings)"
grep -q '"category" = "My Tool";' <<<"$stable_strings"
ok "stable category" $?
grep -q '"category" = "My Tool (Dev)";' <<<"$dev_strings"
ok "dev category" $?
check ".vwstrings keeps its BOM" \
	[ "$(head -c 2 resources/MyTool.vwr/Strings/MyTool.vwstrings | od -An -tx1 | tr -d ' ')" = "fffe" ]
grep -q $'\r' <<<"$stable_strings"
ok ".vwstrings keeps CRLF" $?

new_uuids="$(grep -ho 'UUID: [0-9a-f-]*' src/Extensions/Ext*Menu.cpp | sort)"
check "four UUIDs" [ "$(sort -u <<<"$new_uuids" | wc -l)" -eq 4 ]
check "UUIDs are new" [ -z "$(comm -12 <(printf '%s\n' "$old_uuids") <(printf '%s\n' "$new_uuids"))" ]

# コメントの UUID と IMPLEMENT_VWMenuExtension の値が同じものであること。
mismatch="$(python3 - <<'PY'
import glob, re
text = "".join(open(p).read() for p in sorted(glob.glob("src/Extensions/Ext*Menu.cpp")))
for m in re.finditer(r"// UUID: ([0-9a-f-]{36}).*?/\*UUID\*/ ([^)]*)\)", text, re.S):
	hexes = "".join(v.strip()[2:] for v in m.group(2).split(","))
	if hexes != m.group(1).replace("-", ""):
		print(m.group(1))
PY
)"
check "UUID comments match the values ($mismatch)" [ -z "$mismatch" ]

grep -q '"com.example.vectorworks.MyTool" "stable"' CMakeLists.txt &&
	grep -q 'com.example.vectorworks.MyToolDev' CMakeLists.txt
ok "bundle ids" $?
grep -q '"CExtMenuMyTool_MyToolDev"' src/BuildConfig.h && grep -q '"CExtMenuMyTool_MyTool"' src/BuildConfig.h
ok "universal names" $?
grep -q '"CExtMenuMyToolUpdate_MyToolDev"' src/BuildConfig.h &&
	grep -q '"CExtMenuMyToolUpdate_MyTool"' src/BuildConfig.h
ok "universal names of the update command" $?
grep -q 'me/vectorworks-my-tool' scripts/vw-update.sh && grep -q 'me/vectorworks-my-tool' scripts/vw-update.ps1 &&
	grep -q 'me/vectorworks-my-tool' scripts/ci-common.sh
ok "updater repository" $?
git diff --quiet HEAD -- docs/upstream-sync.md LICENSE NOTICE
ok "the ledger and the licence are not rewritten" $?

git add -A && git -c user.name=t -c user.email=t@example.com commit -qm renamed
python3 scripts/rename.py Other com.example.Other me/other >/dev/null 2>&1
rc=$?
check "a second run exits 1" [ "$rc" -eq 1 ]
check "a second run changes nothing" git diff --quiet HEAD -- CMakeLists.txt resources

python3 scripts/rename.py 9bad com.example.x me/x >/dev/null 2>&1
rc=$?
check "a bad name is refused" [ "$rc" -eq 2 ]

echo "rename.test.sh: $CHECKS checks, $FAILURES failed"
[ "$FAILURES" -eq 0 ]
