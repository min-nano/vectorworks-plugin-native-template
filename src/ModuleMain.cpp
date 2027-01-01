//
//	ModuleMain.cpp
//
//	Main entry point for the Vectorworks plug-in module. Vectorworks loads the
//	built .vwlibrary and calls plugin_module_main to register the extensions it
//	provides.
//

#include "PluginPrefix.h"
#include "BuildConfig.h"
#include "Extensions/ExtMenu.h"
#include "Extensions/ExtUpdateMenu.h"

// Identifier used by Vectorworks to locate this plug-in's resources (.vwr) at
// run time. Must match the base name of the packaged .vwr ("SamplePlugin.vwr"
// for the stable build, "SamplePluginDev.vwr" for the dev build). See
// BuildConfig.h.
const char* DefaultPluginVWRIdentifier()
{
	return PLUGIN_VWR_ID;
}

//------------------------------------------------------------------
// Report the SDK version this plug-in was compiled against so Vectorworks can
// decide whether it is safe to load.
extern "C" Sint32 GS_EXTERNAL_ENTRY plugin_module_ver()
{
	return SDK_VERSION;
}

//------------------------------------------------------------------
// Module entry point.
// More info: https://github.com/Vectorworks/developer-sdk/blob/main/Info/Plug-in%20Module.md
// (The old developer.vectorworks.net wiki has been retired; the SDK docs now
// live in the Vectorworks/developer-sdk repository — see README "SDK ドキュメント".)
//
extern "C" Sint32 GS_EXTERNAL_ENTRY plugin_module_main(Sint32 action, void* moduleInfo,
													   const VWIID& iid,
													   IVWUnknown*& inOutInterface, CallBackPtr cbp)
{
	// Initialize the VCOM (Vectorworks Component Object Model) mechanism.
	::GS_InitializeVCOM(cbp);

	// No update check here. It runs from the "check for updates" menu command only
	// (Extensions/ExtUpdateMenu.cpp): a network request at start-up would make every
	// launch wait, and asking Vectorworks to restart itself only works once it is
	// fully running (see docs/auto-update.md).

	Sint32 reply = 0L;

	using namespace VWFC::PluginSupport;

	// Register the menu commands: the sample command and "check for updates".
	REGISTER_Extension<SamplePlugin::CExtMenuSample>(GROUPID_ExtensionMenu, action, moduleInfo, iid,
													 inOutInterface, cbp, reply);
	REGISTER_Extension<SamplePlugin::CExtMenuSampleUpdate>(
		GROUPID_ExtensionMenu, action, moduleInfo, iid, inOutInterface, cbp, reply);

	return reply;
}
