//
//	Updater.h
//
//	Drives the plug-in's self-update using NATIVE Vectorworks dialogs
//	(gSDK->AlertInform / gSDK->AlertQuestion). The network + install mechanics
//	are delegated to a bundled updater script (macOS: vw-update.sh via bash;
//	Windows: vw-update.ps1 via PowerShell) shipped alongside the installed
//	plug-in (it runs non-interactively and prints machine-readable output; see
//	its q-stable / q-dev / do-install modes), while every user-facing dialog is
//	shown by the plug-in itself. So nobody has to open a terminal.
//
//	The check runs from the "check for updates" menu command only
//	(Extensions/ExtUpdateMenu.cpp), never at start-up. What it does depends on the
//	channel:
//	  * STABLE: compare the installed build with the latest published one and, if a
//	    newer one exists, ask (native yes/no) whether to install it.
//	  * DEV: let the user pick which branch's build to use and install it.
//	After an install it offers to restart Vectorworks, because a compiled plug-in is
//	only loaded at start-up. Vectorworks restarts itself
//	(gSDK->CloseAllFilesAndQuitVectorworks), which only works while it is fully
//	running: requested while plug-ins were still loading, it failed with an error
//	about reading support files (seen in a plug-in derived from this template). Do
//	not call this from plugin_module_main.
//

#pragma once

namespace SamplePlugin
{
	// Check for updates for this build's channel, reporting every outcome in a
	// native dialog.
	void RunUpdateCheck();
} // namespace SamplePlugin
