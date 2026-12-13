#pragma once

#include <string>

// Small wrapper around the Win32 profile API.
//
// The file name is resolved relative to the module that contains this code
// (PluginMH2.asi), which means the INI always lives next to the plugin no
// matter what the current working directory of the game is.
class CIniReader
{
public:
	// Pass nullptr (or "") to use "<module name>.ini" next to the plugin.
	explicit CIniReader(const char* szFileName = nullptr);

	int         ReadInteger(const char* szSection, const char* szKey, int iDefaultValue) const;
	float       ReadFloat(const char* szSection, const char* szKey, float fltDefaultValue) const;
	bool        ReadBoolean(const char* szSection, const char* szKey, bool bolDefaultValue) const;
	std::string ReadString(const char* szSection, const char* szKey, const char* szDefaultValue) const;

	void WriteInteger(const char* szSection, const char* szKey, int iValue) const;
	void WriteFloat(const char* szSection, const char* szKey, float fltValue) const;
	void WriteBoolean(const char* szSection, const char* szKey, bool bolValue) const;
	void WriteString(const char* szSection, const char* szKey, const char* szValue) const;

	const std::string& GetPath() const { return m_szFileName; }

private:
	std::string m_szFileName;
};
