// dllmain.cpp : Defines the entry point for the DLL application.
#include "pch.h"
#include "code/Logger.h"
#include "code/CSettingsManager.h"
#include "code/CStuff.h"
#include "code/CCleanHeadshots.h"
#include "code/CDecalsFix.h"
#include "code/plugin/eFirstPerson.h"
#include "code/plugin/eFOVAdjustment.h"
#include "code/plugin/eMh2Patch.h"
#include "code/plugin/eWindowed.h"
#include "MemoryMgr.h"

#define PLUGINMH2_VERSION "2.0.0"

using namespace Memory::VP;

void  GenericDummy() { }

namespace
{
	bool g_initialized = false;

	// Manhunt 2 has no ASLR and is expected at its preferred base. Reading the
	// version string is a cheap way to make sure we were not injected into some
	// other game by accident.
	bool IsSupportedExecutable()
	{
		__try
		{
			return *reinterpret_cast<int*>(0x63BC93) == 'hnaM';
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			return false;
		}
	}

	void Init()
	{
		SettingsMgr->Init();

		if (!SettingsMgr->bEnableLog)
			Logger::Shutdown();

		Logger::Log("PluginMH2 v%s initializing", PLUGINMH2_VERSION);

#ifdef _DEBUG
		if (!GetConsoleWindow())
		{
			AllocConsole();
			FILE* dummy = nullptr;
			freopen_s(&dummy, "CONIN$", "r", stdin);
			freopen_s(&dummy, "CONOUT$", "w", stdout);
			freopen_s(&dummy, "CONOUT$", "w", stderr);
		}
#endif // DEBUG

		CStuff::HeapGeneration();

		// Must run before the game creates its Direct3D 9 device.
		eWindowed::Init();

		if (SettingsMgr->bForceRatsToAppear)
		{
			Patch<int>(0x7942B4, 32);
			InjectHook(0x5EE9D0, CStuff::HookSetMaxNumberOfRats, PATCH_JUMP);
		}

		if (SettingsMgr->bEnable60FPSPatch)
			Patch<short>(0x40D2A3, 0x412B);

		if (SettingsMgr->bEnableAllExecutionLevelsForFirearms)
			InjectHook(0x599879, CStuff::HookIsFirearm, PATCH_CALL);

		if (SettingsMgr->bEnableCleanHeadshots)
			InjectHook(0x5097F1, CCleanHeadshots::HookExtraWeaponCheck, PATCH_JUMP);

		if (SettingsMgr->bDisableLegalScreen)
		{
			Patch<int>(0x53FC68, 0);
			Patch<int>(0x53FC50, 0);
			Patch<int>(0x53FC6F, 0);
			Patch<char>(0x6596FC, 0x00);
		}

		if (SettingsMgr->bDisableCameraShake)
			Patch<char>(0x5956CA + 1, static_cast<char>(0x85));

		if (SettingsMgr->bFixDisappearingDecals)
		{
			InjectHook(0x5EE343, 0x57FF10);
			InjectHook(0x5EDE3B, CDecalsFix::Vector3Add);
		}

		if (SettingsMgr->bDisableExecutionCamera)
		{
			Nop(0x5B2630, 7);
			InjectHook(0x5B2630, CStuff::DisableExecutionCamera, PATCH_JUMP);
		}

		// Ported from MAJEST1C_R3's mh2Patch.
		if (SettingsMgr->bEnableCameraPitchFix)
			Mh2Patch::InitCameraPitchFix();

		if (SettingsMgr->bFixExecutionDecals)
			Mh2Patch::InitExecutionDecalsFix();

		if (SettingsMgr->bFirstPersonMode)
		{
			eFirstPerson::Init();
			SettingsMgr->bDisableCloseupTransparency = true;
		}

		if (SettingsMgr->fFOVFactor > 0.0f)
			eFOVAdjustment::Init();

		if (SettingsMgr->bDisableCloseupTransparency)
			InjectHook(0x592650, GenericDummy, PATCH_JUMP);

		Logger::Log("PluginMH2 initialized successfully");
	}
}

extern "C"
{
	__declspec(dllexport) void InitializeASI()
	{
		if (g_initialized)
			return;

		Logger::Init();
		Logger::Log("PluginMH2 v%s loading", PLUGINMH2_VERSION);

		if (!IsSupportedExecutable())
		{
			Logger::Log("Unsupported executable - aborting");
			Logger::Shutdown();
			MessageBoxA(nullptr,
				"PluginMH2 was loaded into an unsupported executable.\n\n"
				"Make sure Manhunt 2 is installed and that the ASI loader is working correctly.",
				"PluginMH2", MB_ICONERROR);
			return;
		}

		g_initialized = true;

		__try
		{
			Init();
		}
		__except (EXCEPTION_EXECUTE_HANDLER)
		{
			Logger::Log("Unhandled exception 0x%08X during initialization",
				GetExceptionCode());
			Logger::Shutdown();

			MessageBoxA(nullptr,
				"PluginMH2 failed to initialize.\n\n"
				"Check PluginMH2.log next to the plugin for details.",
				"PluginMH2", MB_ICONERROR);
		}
	}
}
