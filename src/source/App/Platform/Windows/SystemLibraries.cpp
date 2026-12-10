// Windows libraries are loaded from the Windows folder only, never from a copy
// which lies next to the game. Only compiled into the game executable with MSVC.

#include <windows.h>

#include <delayimp.h>

#include <cstring>

namespace
{
// Libraries which the game, or one of the libraries shipped with it, loads and
// which Windows would otherwise look for in the game folder first.
constexpr const char* WindowsLibraries[] = {
    "bcrypt.dll", "crypt32.dll", "d3d11.dll",   "d3d12.dll",    "dinput8.dll",   "dsound.dll",
    "dwmapi.dll", "dxgi.dll",    "hid.dll",     "iphlpapi.dll", "opengl32.dll",  "secur32.dll",
    "usp10.dll",  "uxtheme.dll", "version.dll", "winmm.dll",    "xinput1_4.dll",
};

HMODULE LoadFromWindowsFolder(const char* name)
{
    return LoadLibraryExA(name, nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
}

// Loads them before anything else asks for them: a library which is already
// loaded is reused by name.
struct WindowsLibraryLoader
{
    WindowsLibraryLoader()
    {
        for (const char* name : WindowsLibraries)
        {
            LoadFromWindowsFolder(name);
        }
    }
};

#pragma warning(suppress : 4073) // "initializers put in library initialization area" is intended
#pragma init_seg(lib)
const WindowsLibraryLoader LoadWindowsLibraries;

// Covers calls into a delay loaded Windows library which happen even earlier.
FARPROC WINAPI OnDelayLoad(unsigned notification, PDelayLoadInfo info)
{
    if (notification == dliNotePreLoadLibrary)
    {
        for (const char* name : WindowsLibraries)
        {
            if (_stricmp(info->szDll, name) == 0)
            {
                return reinterpret_cast<FARPROC>(LoadFromWindowsFolder(name));
            }
        }
    }

    return nullptr;
}
} // namespace

extern "C" const PfnDliHook __pfnDliNotifyHook2 = OnDelayLoad;
