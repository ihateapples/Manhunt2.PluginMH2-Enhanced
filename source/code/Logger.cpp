#include "Logger.h"
#include "../framework.h"

#include <cstdarg>
#include <cstdio>
#include <string>
#include <mutex>

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

namespace
{
	std::mutex  g_logMutex;
	FILE*       g_logFile = nullptr;
	std::string g_logPath;

	std::string GetModuleDirectory()
	{
		char moduleName[MAX_PATH] = {};
		GetModuleFileNameA(reinterpret_cast<HINSTANCE>(&__ImageBase), moduleName, MAX_PATH);

		std::string full(moduleName);
		const size_t slash = full.find_last_of("\\/");
		if (slash == std::string::npos)
			return std::string();

		return full.substr(0, slash + 1);
	}
}

namespace Logger
{
	void Init()
	{
		std::lock_guard<std::mutex> lock(g_logMutex);

		if (g_logFile)
			return;

		g_logPath = GetModuleDirectory() + "PluginMH2.log";
		fopen_s(&g_logFile, g_logPath.c_str(), "a");

		if (g_logFile)
		{
			SYSTEMTIME time;
			GetLocalTime(&time);
			fprintf(g_logFile, "\n===== PluginMH2 started %04d-%02d-%02d %02d:%02d:%02d =====\n",
				time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);
			fflush(g_logFile);
		}
	}

	void Shutdown()
	{
		std::lock_guard<std::mutex> lock(g_logMutex);

		if (g_logFile)
		{
			fclose(g_logFile);
			g_logFile = nullptr;
		}
	}

	void Log(const char* format, ...)
	{
		char buffer[2048] = {};

		va_list args;
		va_start(args, format);
		_vsnprintf_s(buffer, sizeof(buffer), _TRUNCATE, format, args);
		va_end(args);

		OutputDebugStringA(buffer);
		OutputDebugStringA("\n");

		std::lock_guard<std::mutex> lock(g_logMutex);

		if (g_logFile)
		{
			fputs(buffer, g_logFile);
			fputc('\n', g_logFile);
			fflush(g_logFile);
		}
	}
}
