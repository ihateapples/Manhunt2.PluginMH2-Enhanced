#include "CSettingsManager.h"
#include "Logger.h"

#include <Windows.h>
#include <cstdio>

CSettingsManager* SettingsMgr = new CSettingsManager();

namespace
{
	const char* kDefaultConfig =
		"; PluginMH2 configuration\n"
		"; https://github.com/ermaccer/Manhunt2.PluginMH2\n"
		";\n"
		"; true / false are the expected values (1 / 0 and yes / no also work).\n"
		"; Delete this file while the game is closed to regenerate a fresh copy.\n"
		"\n"
		"[Settings]\n"
		"; Removes the legal / copyright screens shown at startup.\n"
		"bDisableLegalScreen = false\n"
		"\n"
		"; Restores the large number of rats/cockroaches seen in the console versions.\n"
		"bForceRatsToAppear = false\n"
		"\n"
		"; Removes the 30 FPS cap. This is a timing patch, so test your setup.\n"
		"bEnable60FPSPatch = false\n"
		"\n"
		"; Heads only explode with shotguns / sniper rifles, like the first Manhunt.\n"
		"bEnableCleanHeadshots = false\n"
		"\n"
		"; Disables the first-person camera shake.\n"
		"bDisableCameraShake = false\n"
		"\n"
		"; Allows firearms to use all three execution levels.\n"
		"; Note: extra assets may be needed for this to be fully complete.\n"
		"bEnableAllExecutionLevelsForFirearms = false\n"
		"\n"
		"; Fixes normal decals disappearing immediately when they hit geometry.\n"
		"bFixDisappearingDecals = false\n"
		"\n"
		"; --- Features ported from MAJEST1C_R3's mh2Patch ---\n"
		"; Replaces the vanilla camera pitch update. Gives a proper Y-axis range,\n"
		"; smoother aiming and camera recoil. Experimental, but widely used.\n"
		"bEnableCameraPitchFix = false\n"
		"\n"
		"; Restores blood / damage decals during executions.\n"
		"bFixExecutionDecals = false\n"
		"; ---------------------------------------------------\n"
		"\n"
		"; Removes the cinematic camera angle during executions.\n"
		"bDisableExecutionCamera = false\n"
		"\n"
		"; --- First person mode ---\n"
		"; Enable first person, then press the key below while in game.\n"
		"bFirstPersonMode = false\n"
		"\n"
		"; Automatically reset the camera when leaving first person mode.\n"
		"bFirstPersonAutoResetCamera = true\n"
		"\n"
		"; Hides the player model when the camera is close (leave false in normal play).\n"
		"bDisableCloseupTransparency = false\n"
		"\n"
		"; Field of view multiplier. 0.0 keeps the game default. Try 1.1 - 1.3.\n"
		"fFOVFactor = 0.0\n"
		"\n"
		"; Streaming memory in MB (0 = game default, max 512).\n"
		"; Setting a higher value can reduce texture pop-in on modern systems.\n"
		"iStreamingMemory = 0\n"
		"\n"
		"; Virtual-key code for the first person 360 camera. Default 90 = Z.\n"
		"iFirstPersonCameraUnlockKey = 90\n"
		"\n"
		"; --- Window ---\n"
		"; Runs the game in a normal resizable desktop window instead of\n"
		"; exclusive fullscreen. The image is stretched to the window size.\n"
		"bWindowedMode = false\n"
		"\n"
		"; Window client size. 0 = use the resolution selected in the game.\n"
		"iWindowWidth = 0\n"
		"iWindowHeight = 0\n"
		"\n"
		"; Write PluginMH2.log next to the plugin. Helpful when reporting issues.\n"
		"bEnableLog = true\n";

	void CreateDefaultConfigIfMissing(const std::string& path)
	{
		const DWORD attributes = GetFileAttributesA(path.c_str());

		if (attributes != INVALID_FILE_ATTRIBUTES)
			return;

		FILE* file = nullptr;
		if (fopen_s(&file, path.c_str(), "wb") != 0 || !file)
			return;

		fputs(kDefaultConfig, file);
		fclose(file);
	}
}

void CSettingsManager::Init()
{
	CIniReader reader("");

	CreateDefaultConfigIfMissing(reader.GetPath());

	bDisableLegalScreen = reader.ReadBoolean("Settings", "bDisableLegalScreen", false);
	bForceRatsToAppear = reader.ReadBoolean("Settings", "bForceRatsToAppear", false);
	bEnable60FPSPatch = reader.ReadBoolean("Settings", "bEnable60FPSPatch", false);
	bEnableCleanHeadshots = reader.ReadBoolean("Settings", "bEnableCleanHeadshots", false);
	bDisableCameraShake = reader.ReadBoolean("Settings", "bDisableCameraShake", false);
	bEnableAllExecutionLevelsForFirearms = reader.ReadBoolean("Settings", "bEnableAllExecutionLevelsForFirearms", false);
	bFixDisappearingDecals = reader.ReadBoolean("Settings", "bFixDisappearingDecals", false);

	bEnableCameraPitchFix = reader.ReadBoolean("Settings", "bEnableCameraPitchFix", false);
	bFixExecutionDecals = reader.ReadBoolean("Settings", "bFixExecutionDecals", false);

	bDisableExecutionCamera = reader.ReadBoolean("Settings", "bDisableExecutionCamera", false);
	bFirstPersonMode = reader.ReadBoolean("Settings", "bFirstPersonMode", false);
	bDisableCloseupTransparency = reader.ReadBoolean("Settings", "bDisableCloseupTransparency", false);
	bFirstPersonAutoResetCamera = reader.ReadBoolean("Settings", "bFirstPersonAutoResetCamera", true);

	bWindowedMode = reader.ReadBoolean("Settings", "bWindowedMode", false);

	bEnableLog = reader.ReadBoolean("Settings", "bEnableLog", true);

	iStreamingMemory = reader.ReadInteger("Settings", "iStreamingMemory", 0);
	iFirstPersonCameraUnlockKey = reader.ReadInteger("Settings", "iFirstPersonCameraUnlockKey", 90);

	iWindowWidth = reader.ReadInteger("Settings", "iWindowWidth", 0);
	iWindowHeight = reader.ReadInteger("Settings", "iWindowHeight", 0);

	fFOVFactor = reader.ReadFloat("Settings", "fFOVFactor", 0.0f);

	if (bEnableLog)
	{
		Logger::Init();
		Logger::Log("Config: %s", reader.GetPath().c_str());
	}
}
