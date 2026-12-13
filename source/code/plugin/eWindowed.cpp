#include "eWindowed.h"
#include "..\CSettingsManager.h"
#include "..\Logger.h"

#include <Windows.h>
#include <d3d9.h>
#include <cstring>

// Manhunt 2 only ships with an exclusive fullscreen mode. This file hooks the
// game's dynamic lookup of Direct3DCreate9 and rewrites the presentation
// parameters so the device is created windowed instead. The game window is then
// given normal desktop styles, which also provides the minimise / maximise /
// close buttons and resize borders.
//
// The rendering resolution is not changed: the backbuffer keeps the size the
// game requested, and Direct3D stretches it into the window. Maximising the
// window therefore works like a borderless fullscreen view.

namespace eWindowed
{
	namespace
	{
		using Direct3DCreate9_t = IDirect3D9* (WINAPI*)(UINT);
		using CreateDevice_t = HRESULT (STDMETHODCALLTYPE*)(IDirect3D9*, UINT, D3DDEVTYPE, HWND,
			DWORD, D3DPRESENT_PARAMETERS*, IDirect3DDevice9**);
		using Reset_t = HRESULT (STDMETHODCALLTYPE*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
		using GetProcAddress_t = FARPROC (WINAPI*)(HMODULE, LPCSTR);

		// Vtable indices from d3d9.h.
		const int kCreateDeviceIndex = 16; // IDirect3D9
		const int kResetIndex = 16;        // IDirect3DDevice9

		GetProcAddress_t g_realGetProcAddress = nullptr;
		Direct3DCreate9_t g_realDirect3DCreate9 = nullptr;
		CreateDevice_t g_realCreateDevice = nullptr;
		Reset_t g_realReset = nullptr;

		bool g_loggedWindowed = false;

		HRESULT STDMETHODCALLTYPE CreateDeviceHook(IDirect3D9* self, UINT adapter, D3DDEVTYPE deviceType,
			HWND focusWindow, DWORD behaviorFlags, D3DPRESENT_PARAMETERS* presentationParameters,
			IDirect3DDevice9** device);
		HRESULT STDMETHODCALLTYPE ResetHook(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* presentationParameters);

		bool PatchVtableEntry(void* object, int index, void* replacement, void** original)
		{
			if (!object)
				return false;

			void** vtable = *reinterpret_cast<void***>(object);

			if (!vtable || !vtable[index])
				return false;

			DWORD oldProtect = 0;
			if (!VirtualProtect(&vtable[index], sizeof(void*), PAGE_READWRITE, &oldProtect))
				return false;

			if (original)
				*original = vtable[index];

			vtable[index] = replacement;

			DWORD ignored = 0;
			VirtualProtect(&vtable[index], sizeof(void*), oldProtect, &ignored);
			return true;
		}

		void ApplyWindowStyle(HWND hwnd, UINT width, UINT height)
		{
			if (!hwnd || !IsWindow(hwnd))
				return;

			if (width == 0 || height == 0)
			{
				RECT client = { 0, 0, 0, 0 };
				GetClientRect(hwnd, &client);
				width = static_cast<UINT>(client.right - client.left);
				height = static_cast<UINT>(client.bottom - client.top);
			}

			if (width == 0 || height == 0)
			{
				width = 1280;
				height = 720;
			}

			LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);
			style &= ~(WS_POPUP | WS_CAPTION | WS_THICKFRAME | WS_MINIMIZEBOX |
				WS_MAXIMIZEBOX | WS_SYSMENU | WS_BORDER | WS_DLGFRAME);
			style |= WS_OVERLAPPEDWINDOW | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;

			SetWindowLongPtrW(hwnd, GWL_STYLE, style);

			LONG_PTR exStyle = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
			exStyle &= ~(WS_EX_TOPMOST | WS_EX_TOOLWINDOW);
			exStyle |= WS_EX_APPWINDOW;
			SetWindowLongPtrW(hwnd, GWL_EXSTYLE, exStyle);

			HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
			MONITORINFO info = { sizeof(info) };
			GetMonitorInfoW(monitor, &info);

			RECT rect = { 0, 0, static_cast<LONG>(width), static_cast<LONG>(height) };
			AdjustWindowRectEx(&rect, static_cast<DWORD>(style), FALSE, static_cast<DWORD>(exStyle));

			const int windowWidth = rect.right - rect.left;
			const int windowHeight = rect.bottom - rect.top;
			const int workWidth = info.rcWork.right - info.rcWork.left;
			const int workHeight = info.rcWork.bottom - info.rcWork.top;

			int x = info.rcWork.left + (workWidth - windowWidth) / 2;
			int y = info.rcWork.top + (workHeight - windowHeight) / 2;

			if (windowWidth > workWidth)
				x = info.rcWork.left;
			if (windowHeight > workHeight)
				y = info.rcWork.top;

			SetWindowPos(hwnd, nullptr, x, y, windowWidth, windowHeight,
				SWP_NOZORDER | SWP_FRAMECHANGED | SWP_SHOWWINDOW);
			ShowWindow(hwnd, SW_SHOWNORMAL);

			if (!g_loggedWindowed)
			{
				Logger::Log("Windowed mode: game window restyled (%ux%u client)", width, height);
				g_loggedWindowed = true;
			}
		}

		void FixPresentParameters(D3DPRESENT_PARAMETERS* params, HWND fallbackWindow)
		{
			if (!params)
				return;

			HWND hwnd = params->hDeviceWindow ? params->hDeviceWindow : fallbackWindow;

			params->Windowed = TRUE;

			if (hwnd)
				params->hDeviceWindow = hwnd;

			if (hwnd && (!params->BackBufferWidth || !params->BackBufferHeight))
			{
				RECT client = { 0, 0, 0, 0 };
				GetClientRect(hwnd, &client);
				params->BackBufferWidth = static_cast<UINT>(client.right - client.left);
				params->BackBufferHeight = static_cast<UINT>(client.bottom - client.top);
			}

			if (SettingsMgr && SettingsMgr->iWindowWidth > 0)
				params->BackBufferWidth = static_cast<UINT>(SettingsMgr->iWindowWidth);
			if (SettingsMgr && SettingsMgr->iWindowHeight > 0)
				params->BackBufferHeight = static_cast<UINT>(SettingsMgr->iWindowHeight);

			if (!params->BackBufferWidth)
				params->BackBufferWidth = 1280;
			if (!params->BackBufferHeight)
				params->BackBufferHeight = 720;

			// Windowed mode cannot use a fullscreen refresh rate or FLIP swap
			// effect. A 32 bit backbuffer is the safest common format.
			params->FullScreen_RefreshRateInHz = 0;
			params->PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

			if (params->SwapEffect == D3DSWAPEFFECT_FLIP)
				params->SwapEffect = D3DSWAPEFFECT_DISCARD;

			if (params->BackBufferFormat == D3DFMT_UNKNOWN)
				params->BackBufferFormat = D3DFMT_X8R8G8B8;
		}

		HRESULT STDMETHODCALLTYPE CreateDeviceHook(IDirect3D9* self, UINT adapter, D3DDEVTYPE deviceType,
			HWND focusWindow, DWORD behaviorFlags, D3DPRESENT_PARAMETERS* presentationParameters,
			IDirect3DDevice9** device)
		{
			if (!g_realCreateDevice || !presentationParameters)
				return D3DERR_INVALIDCALL;

			D3DPRESENT_PARAMETERS params = *presentationParameters;
			FixPresentParameters(&params, focusWindow);

			HRESULT result = g_realCreateDevice(self, adapter, deviceType, focusWindow, behaviorFlags,
				&params, device);

			// Some drivers refuse multisampling or a particular backbuffer
			// format in windowed mode. Retry with conservative settings.
			if (FAILED(result))
			{
				params.MultiSampleType = D3DMULTISAMPLE_NONE;
				params.MultiSampleQuality = 0;
				params.SwapEffect = D3DSWAPEFFECT_DISCARD;
				params.BackBufferFormat = D3DFMT_X8R8G8B8;
				result = g_realCreateDevice(self, adapter, deviceType, focusWindow, behaviorFlags,
					&params, device);
			}

			if (SUCCEEDED(result) && device && *device)
			{
				ApplyWindowStyle(params.hDeviceWindow, params.BackBufferWidth, params.BackBufferHeight);

				void* originalReset = nullptr;
				if (PatchVtableEntry(*device, kResetIndex,
						reinterpret_cast<void*>(&ResetHook), &originalReset))
				{
					g_realReset = reinterpret_cast<Reset_t>(originalReset);
				}
			}

			return result;
		}

		HRESULT STDMETHODCALLTYPE ResetHook(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* presentationParameters)
		{
			if (!g_realReset || !presentationParameters)
				return D3DERR_INVALIDCALL;

			D3DPRESENT_PARAMETERS params = *presentationParameters;
			FixPresentParameters(&params, nullptr);

			HRESULT result = g_realReset(device, &params);

			if (SUCCEEDED(result))
				ApplyWindowStyle(params.hDeviceWindow, params.BackBufferWidth, params.BackBufferHeight);

			return result;
		}

		IDirect3D9* WINAPI Direct3DCreate9Hook(UINT sdkVersion)
		{
			IDirect3D9* d3d = g_realDirect3DCreate9 ? g_realDirect3DCreate9(sdkVersion) : nullptr;

			if (d3d)
			{
				void* originalCreateDevice = nullptr;
				if (PatchVtableEntry(d3d, kCreateDeviceIndex,
						reinterpret_cast<void*>(&CreateDeviceHook), &originalCreateDevice))
				{
					g_realCreateDevice = reinterpret_cast<CreateDevice_t>(originalCreateDevice);
				}
				else
				{
					Logger::Log("Windowed mode: could not patch IDirect3D9::CreateDevice");
				}
			}

			return d3d;
		}

		FARPROC WINAPI GetProcAddressHook(HMODULE module, LPCSTR name)
		{
			FARPROC result = g_realGetProcAddress ? g_realGetProcAddress(module, name) : nullptr;

			if (result && name && std::strcmp(name, "Direct3DCreate9") == 0)
			{
				g_realDirect3DCreate9 = reinterpret_cast<Direct3DCreate9_t>(result);
				return reinterpret_cast<FARPROC>(&Direct3DCreate9Hook);
			}

			return result;
		}

		bool HookImport(HMODULE module, const char* procName, void* replacement, void** original)
		{
			if (!module)
				return false;

			BYTE* base = reinterpret_cast<BYTE*>(module);
			IMAGE_DOS_HEADER* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);

			if (dos->e_magic != IMAGE_DOS_SIGNATURE)
				return false;

			IMAGE_NT_HEADERS* nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);

			if (nt->Signature != IMAGE_NT_SIGNATURE)
				return false;

			IMAGE_DATA_DIRECTORY* directory =
				&nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];

			if (!directory->VirtualAddress)
				return false;

			IMAGE_IMPORT_DESCRIPTOR* descriptor =
				reinterpret_cast<IMAGE_IMPORT_DESCRIPTOR*>(base + directory->VirtualAddress);

			for (; descriptor->Name; ++descriptor)
			{
				IMAGE_THUNK_DATA* thunk =
					reinterpret_cast<IMAGE_THUNK_DATA*>(base + descriptor->FirstThunk);

				IMAGE_THUNK_DATA* nameThunk = descriptor->OriginalFirstThunk
					? reinterpret_cast<IMAGE_THUNK_DATA*>(base + descriptor->OriginalFirstThunk)
					: thunk;

				for (; thunk->u1.Function; ++thunk, ++nameThunk)
				{
					if (IMAGE_SNAP_BY_ORDINAL(nameThunk->u1.Ordinal))
						continue;

					IMAGE_IMPORT_BY_NAME* import =
						reinterpret_cast<IMAGE_IMPORT_BY_NAME*>(base + nameThunk->u1.AddressOfData);

					if (std::strcmp(reinterpret_cast<const char*>(import->Name), procName) != 0)
						continue;

					DWORD oldProtect = 0;
					if (!VirtualProtect(&thunk->u1.Function, sizeof(void*), PAGE_READWRITE, &oldProtect))
						return false;

					if (original)
						*original = reinterpret_cast<void*>(thunk->u1.Function);

					thunk->u1.Function = reinterpret_cast<ULONG_PTR>(replacement);

					DWORD ignored = 0;
					VirtualProtect(&thunk->u1.Function, sizeof(void*), oldProtect, &ignored);
					return true;
				}
			}

			return false;
		}
	}

	void Init()
	{
		if (!SettingsMgr || !SettingsMgr->bWindowedMode)
			return;

		HMODULE executable = GetModuleHandleW(nullptr);
		void* originalGetProcAddress = nullptr;

		if (!HookImport(executable, "GetProcAddress", reinterpret_cast<void*>(&GetProcAddressHook),
				&originalGetProcAddress))
		{
			Logger::Log("Windowed mode: could not hook GetProcAddress");
			return;
		}

		g_realGetProcAddress = reinterpret_cast<GetProcAddress_t>(originalGetProcAddress);
		Logger::Log("Windowed mode: enabled");
	}
}
