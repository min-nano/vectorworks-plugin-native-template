//
//	ExtUpdateMenu.h
//
//	The "check for updates" menu command: the only place the plug-in looks for a
//	newer build. The work itself is in src/Updater.h.
//

#pragma once

#include "VectorworksSDK.h"

namespace SamplePlugin
{
	using namespace VWFC::PluginSupport;

	// ------------------------------------------------------------------------
	// The code that actually runs when the menu command is picked.
	class CSampleMenuUpdate_EventSink : public VWMenu_EventSink
	{
	public:
		CSampleMenuUpdate_EventSink(IVWUnknown* parent);
		~CSampleMenuUpdate_EventSink() override;

		void DoInterface() override;
	};

	// ------------------------------------------------------------------------
	// The menu command extension itself.
	class CExtMenuSampleUpdate : public VWExtensionMenu
	{
		DEFINE_VWMenuExtension;

	public:
		CExtMenuSampleUpdate(CallBackPtr cbp);
		~CExtMenuSampleUpdate() override;
	};
} // namespace SamplePlugin
