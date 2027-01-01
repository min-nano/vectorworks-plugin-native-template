//
//	UpdaterFlow.cpp
//
//	The two update flows, written against IUpdaterHost (UpdaterHost.h)
//	instead of the SDK. This file includes NO Vectorworks header, so it compiles
//	and runs on a plain toolchain and is linked into both the plug-in and the
//	unit tests. All decisions delegate to the pure helpers in UpdaterParse.h; all
//	side effects go through the injected host.
//

#include "UpdaterHost.h"
#include "UpdaterParse.h"

#include <string>
#include <vector>

using namespace SamplePlugin::UpdaterParse;

namespace SamplePlugin
{
	namespace
	{
		// Run the bundled installer for one plug-in via the host. Returns true on
		// success; fills errorOut with the script's message (or a fallback) on
		// failure. The "could not start" wording is kept here, next to the flow,
		// rather than in the host.
		bool Install(IUpdaterHost& host, const std::string& url, const std::string& name,
					 std::string& errorOut)
		{
			std::string out;
			if (!host.RunScript({"do-install", url, name}, out))
			{
				errorOut = "アップデータを起動できませんでした。";
				return false;
			}
			if (InstallReportedOk(out))
				return true;

			errorOut = InstallErrorText(out, "インストールに失敗しました。");
			return false;
		}

		// The check itself failed: say why (the script's own message if it gave one).
		void InformCheckFailed(IUpdaterHost& host, const std::string& out)
		{
			host.Inform("更新を確認できませんでした。",
						InstallErrorText(out, "アップデータを起動できませんでした。"));
		}

		// The new build is installed but only loads at the next start-up, so offer to
		// restart now. "後で" needs no further notice: this dialog already said that a
		// restart is required.
		void OfferRestart(IUpdaterHost& host, const std::string& text, const std::string& detail)
		{
			if (!host.Ask(text,
						  detail + "\n\n反映するには Vectorworks の再起動が必要です。\n"
								   "今すぐ再起動しますか？（開いているファイルは保存を確認します）",
						  "再起動", "後で"))
				return;
			if (!host.Restart())
				host.Inform("再起動できませんでした。",
							"更新は完了しています。手動で Vectorworks を再起動してください。");
		}
	} // namespace

	void RunStableUpdateCheckWith(IUpdaterHost& host)
	{
		std::string out;
		if (!host.RunScript({"q-stable"}, out) || !ValueOf(out, "error").empty())
		{
			InformCheckFailed(host, out);
			return;
		}

		StableStatus const st = EvaluateStable(out);
		if (!st.offerUpdate)
		{
			// Without an error line this is either an up-to-date install or output
			// that is missing a field (see EvaluateStable).
			if (st.latest.empty() || st.url.empty())
				host.Inform("更新を確認できませんでした。", "リリースの情報が不完全です。");
			else
				host.Inform("最新の安定版です。", "インストール済み: " + st.installed);
			return;
		}

		std::string const shownInstalled = st.installed.empty() ? "none" : st.installed;
		if (!host.Ask("新しい安定版ビルドがあります。今すぐインストールしますか？",
					  "インストール済み: " + shownInstalled + "\n最新: " + st.latest,
					  "インストール", "後で"))
			return;

		std::string err;
		if (Install(host, st.url, "SamplePlugin", err))
			OfferRestart(host, "SamplePlugin を更新しました。", "build: " + st.latest);
		else
			host.Inform("更新に失敗しました。", err);
	}

	void RunDevUpdateCheckWith(IUpdaterHost& host, const std::string& runningBranch,
							   const std::string& runningCommit)
	{
		std::string out;
		// The script always prints installed= when it ran; without it nothing was
		// checked (e.g. PowerShell blocked by policy), which must not read as "no builds".
		if (!host.RunScript({"q-dev"}, out) || !ValueOf(out, "error").empty() ||
			ValueOf(out, "installed").empty())
		{
			InformCheckFailed(host, out);
			return;
		}

		// Judged by what is on disk, so that after postponing a restart the user can
		// still go back to the running build (see ResolveCurrentDevBuild).
		DevBuild const current = ResolveCurrentDevBuild(out, runningBranch, runningCommit);

		// Candidates to switch TO: every prerelease except the current build.
		std::vector<DevBuild> others = DevSwitchCandidates(out, current.commit);

		// Nothing to choose between: no prereleases exist, or the only ones are
		// the current build itself. The picker would show a single "keep current"
		// row, so just say so.
		if (others.empty())
		{
			host.Inform("切り替えられる開発版ビルドはありません。",
						"現在: " + current.name + " (" + current.commit + ")");
			return;
		}

		// One drop-down listing everything: entry 0 is the current build,
		// entries 1.. are the other prereleases.
		std::vector<std::string> items;
		items.push_back("現在: " + current.name + " (" + current.commit + ") ― インストール済み");
		for (const DevBuild& b : others)
			items.push_back(b.name + "  (" + b.commit + ")");

		int const sel = host.PickBuild(items, /*initialSel*/ 0);
		if (sel < 0)
			return; // cancelled -> keep the installed build

		// Map the selection back to a candidate (entry 0 or an out-of-range value
		// both mean "keep the installed build"). See ResolveDevSelection.
		int const idx = ResolveDevSelection(static_cast<short>(sel), others.size());
		if (idx < 0)
			return;
		const DevBuild& pick = others[static_cast<std::size_t>(idx)];

		std::string err;
		if (Install(host, pick.url, "SamplePluginDev", err))
			OfferRestart(host, "開発版ビルドをインストールしました。",
						 "branch: " + pick.name + "\ncommit: " + pick.commit);
		else
			host.Inform("インストールに失敗しました。", err);
	}
} // namespace SamplePlugin
