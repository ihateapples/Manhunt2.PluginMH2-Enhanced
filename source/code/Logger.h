#pragma once

namespace Logger
{
	// Opens (or creates) PluginMH2.log next to the plugin.
	void Init();
	void Shutdown();

	// printf-style logging. Safe to call before Init (falls back to debugger).
	void Log(const char* format, ...);
}
