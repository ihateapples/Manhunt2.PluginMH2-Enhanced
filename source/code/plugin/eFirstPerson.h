#pragma once

#include <atomic>

class eFirstPerson {
public:
	static std::atomic<bool> m_bUnlockCamera;

	static void _null();
	static void Init();
	static void LookaroundUpdate();
	static void LookaroundHook();

	static void InputThread();
};
