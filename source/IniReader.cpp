#include "pch.h"
#include "IniReader.h"

#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>

EXTERN_C IMAGE_DOS_HEADER __ImageBase;

namespace
{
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

	std::string GetModuleStem()
	{
		char moduleName[MAX_PATH] = {};
		GetModuleFileNameA(reinterpret_cast<HINSTANCE>(&__ImageBase), moduleName, MAX_PATH);

		std::string full(moduleName);
		const size_t slash = full.find_last_of("\\/");
		const size_t dot = full.find_last_of('.');

		const size_t start = (slash == std::string::npos) ? 0 : slash + 1;

		if (dot == std::string::npos || dot < start)
			return full.substr(start);

		return full.substr(start, dot - start);
	}
}

CIniReader::CIniReader(const char* szFileName)
{
	const std::string directory = GetModuleDirectory();

	if (szFileName && szFileName[0] != '\0')
		m_szFileName = directory + szFileName;
	else
		m_szFileName = directory + GetModuleStem() + ".ini";
}

int CIniReader::ReadInteger(const char* szSection, const char* szKey, int iDefaultValue) const
{
	return static_cast<int>(GetPrivateProfileIntA(szSection, szKey, iDefaultValue, m_szFileName.c_str()));
}

float CIniReader::ReadFloat(const char* szSection, const char* szKey, float fltDefaultValue) const
{
	char szResult[255] = {};
	char szDefault[255] = {};
	_snprintf_s(szDefault, sizeof(szDefault), _TRUNCATE, "%f", fltDefaultValue);

	GetPrivateProfileStringA(szSection, szKey, szDefault, szResult, sizeof(szResult), m_szFileName.c_str());
	return static_cast<float>(atof(szResult));
}

bool CIniReader::ReadBoolean(const char* szSection, const char* szKey, bool bolDefaultValue) const
{
	char szResult[255] = {};
	char szDefault[255] = {};
	_snprintf_s(szDefault, sizeof(szDefault), _TRUNCATE, "%s", bolDefaultValue ? "True" : "False");

	GetPrivateProfileStringA(szSection, szKey, szDefault, szResult, sizeof(szResult), m_szFileName.c_str());

	return _stricmp(szResult, "true") == 0
		|| _stricmp(szResult, "yes") == 0
		|| _stricmp(szResult, "on") == 0
		|| atoi(szResult) != 0;
}

std::string CIniReader::ReadString(const char* szSection, const char* szKey, const char* szDefaultValue) const
{
	char szResult[255] = {};

	GetPrivateProfileStringA(szSection, szKey, szDefaultValue ? szDefaultValue : "",
		szResult, sizeof(szResult), m_szFileName.c_str());

	return szResult;
}

void CIniReader::WriteInteger(const char* szSection, const char* szKey, int iValue) const
{
	char szValue[255] = {};
	_snprintf_s(szValue, sizeof(szValue), _TRUNCATE, "%d", iValue);
	WritePrivateProfileStringA(szSection, szKey, szValue, m_szFileName.c_str());
}

void CIniReader::WriteFloat(const char* szSection, const char* szKey, float fltValue) const
{
	char szValue[255] = {};
	_snprintf_s(szValue, sizeof(szValue), _TRUNCATE, "%f", fltValue);
	WritePrivateProfileStringA(szSection, szKey, szValue, m_szFileName.c_str());
}

void CIniReader::WriteBoolean(const char* szSection, const char* szKey, bool bolValue) const
{
	WritePrivateProfileStringA(szSection, szKey, bolValue ? "True" : "False", m_szFileName.c_str());
}

void CIniReader::WriteString(const char* szSection, const char* szKey, const char* szValue) const
{
	WritePrivateProfileStringA(szSection, szKey, szValue ? szValue : "", m_szFileName.c_str());
}
