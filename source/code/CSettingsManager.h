#pragma once

#include "..\IniReader.h"

class CSettingsManager {
public:
	void Init();

	// vars
	bool bDisableLegalScreen;
	bool bForceRatsToAppear;
	bool bEnable60FPSPatch;
	bool bEnableCleanHeadshots;
	bool bDisableCameraShake;
	bool bEnableAllExecutionLevelsForFirearms;
	bool bFixDisappearingDecals;

	// Ported from MAJEST1C_R3's mh2Patch
	bool bEnableCameraPitchFix;
	bool bFixExecutionDecals;

	bool bDisableExecutionCamera;
	bool bDisableCloseupTransparency;

	bool bFirstPersonMode;
	bool bFirstPersonAutoResetCamera;

	// Runs the game in a normal resizable desktop window instead of
	// exclusive fullscreen.
	bool bWindowedMode;

	bool bEnableLog;

	int  iStreamingMemory;
	int  iFirstPersonCameraUnlockKey;

	// 0 = use the resolution selected in the game.
	int  iWindowWidth;
	int  iWindowHeight;

	float fFOVFactor;
};

extern CSettingsManager* SettingsMgr;
