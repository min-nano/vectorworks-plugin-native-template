//
//	ExtUpdateMenu.cpp
//
//	Implementation of the "check for updates" menu command.
//

#include "PluginPrefix.h"
#include "BuildConfig.h"
#include "Extensions/ExtUpdateMenu.h"
#include "Updater.h"

using namespace SamplePlugin;

namespace SamplePlugin
{
	namespace
	{
		// Same category as the sample command, so the plug-in's commands sit together
		// in the workspace editor. EMenuEnableFlags{} = no requirements: checking for
		// updates needs no open document.
		SMenuDef gUpdateMenuDef = {
			/*Needs*/ EMenuEnableFlags{},
			/*NeedsNot*/ EMenuEnableFlags{},
			/*Title*/ {PLUGIN_VWR_ID, "updateTitle"},
			/*Category*/ {PLUGIN_VWR_ID, "category"},
			/*HelpText*/ {PLUGIN_VWR_ID, "updateHelp"},
			/*VersionCreated*/ 31,
			/*VersionModified*/ 0,
			/*VersionRetired*/ 0,
			/*OverrideHelpID*/ ""};
	} // namespace
} // namespace SamplePlugin

// The stable and dev builds MUST use different IDs and universal names so both
// plug-ins can be loaded at once (see ExtMenu.cpp).
//
// NOLINT: same SDK macro and reason as in ExtMenu.cpp.
// NOLINTBEGIN(misc-const-correctness)
#ifdef VW_DEV_BUILD
// UUID: a570be7c-42c3-400c-889f-f50fa933740f  (dev build)
IMPLEMENT_VWMenuExtension(
	/*Extension class*/ CExtMenuSampleUpdate,
	/*Event sink*/ CSampleMenuUpdate_EventSink,
	/*Universal name*/ PLUGIN_UPDATE_UNIVERSAL_NAME,
	/*Version*/ 1,
	/*UUID*/ 0xa570be7c, 0x42c3, 0x400c, 0x88, 0x9f, 0xf5, 0x0f, 0xa9, 0x33, 0x74, 0x0f);
#else
// UUID: 18d82dcd-86c6-486c-8f9b-60289369859d  (stable build)
IMPLEMENT_VWMenuExtension(
	/*Extension class*/ CExtMenuSampleUpdate,
	/*Event sink*/ CSampleMenuUpdate_EventSink,
	/*Universal name*/ PLUGIN_UPDATE_UNIVERSAL_NAME,
	/*Version*/ 1,
	/*UUID*/ 0x18d82dcd, 0x86c6, 0x486c, 0x8f, 0x9b, 0x60, 0x28, 0x93, 0x69, 0x85, 0x9d);
#endif
// NOLINTEND(misc-const-correctness)

// ---------------------------------------------------------------------------
CExtMenuSampleUpdate::CExtMenuSampleUpdate(CallBackPtr cbp) : VWExtensionMenu(cbp, gUpdateMenuDef)
{
}

CExtMenuSampleUpdate::~CExtMenuSampleUpdate() = default;

// ---------------------------------------------------------------------------
CSampleMenuUpdate_EventSink::CSampleMenuUpdate_EventSink(IVWUnknown* parent)
	: VWMenu_EventSink(parent)
{
}

CSampleMenuUpdate_EventSink::~CSampleMenuUpdate_EventSink() = default;

void CSampleMenuUpdate_EventSink::DoInterface()
{
	RunUpdateCheck();
}
