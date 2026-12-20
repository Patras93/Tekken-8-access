#include "winmini.h"

typedef HRESULT (WINAPI *PFN_DirectInput8Create)(HINSTANCE, DWORD, const GUID*, LPVOID*, LPVOID);
typedef HRESULT (WINAPI *PFN_DllCanUnloadNow)();
typedef HRESULT (WINAPI *PFN_DllGetClassObject)(const GUID*, const GUID*, LPVOID*);
typedef HRESULT (WINAPI *PFN_DllRegisterServer)();
typedef HRESULT (WINAPI *PFN_DllUnregisterServer)();
typedef const void* (WINAPI *PFN_GetdfDIJoystick)();

static HMODULE g_self = 0;
static HMODULE g_real = 0;
static PFN_DirectInput8Create g_DirectInput8Create = 0;
static PFN_DllCanUnloadNow g_DllCanUnloadNow = 0;
static PFN_DllGetClassObject g_DllGetClassObject = 0;
static PFN_DllRegisterServer g_DllRegisterServer = 0;
static PFN_DllUnregisterServer g_DllUnregisterServer = 0;
static PFN_GetdfDIJoystick g_GetdfDIJoystick = 0;

static BOOL ensureRealDInput8() {
    if (g_real) return TRUE;
    WCHAR path[512]; path[0] = 0;
    unsigned int n = GetSystemDirectoryW(path, 500);
    if (!n || n >= 500) return FALSE;
    static const WCHAR suffix[] = {'\\','d','i','n','p','u','t','8','.','d','l','l',0};
    if (!wappend16(path, 512, suffix)) return FALSE;
    g_real = LoadLibraryW(path);
    if (!g_real) return FALSE;
    g_DirectInput8Create = (PFN_DirectInput8Create)GetProcAddress(g_real, "DirectInput8Create");
    g_DllCanUnloadNow = (PFN_DllCanUnloadNow)GetProcAddress(g_real, "DllCanUnloadNow");
    g_DllGetClassObject = (PFN_DllGetClassObject)GetProcAddress(g_real, "DllGetClassObject");
    g_DllRegisterServer = (PFN_DllRegisterServer)GetProcAddress(g_real, "DllRegisterServer");
    g_DllUnregisterServer = (PFN_DllUnregisterServer)GetProcAddress(g_real, "DllUnregisterServer");
    g_GetdfDIJoystick = (PFN_GetdfDIJoystick)GetProcAddress(g_real, "GetdfDIJoystick");
    return g_DirectInput8Create != 0;
}

extern "C" void WINAPI Tekken8Accessibility_SetModule(HMODULE self);
extern "C" void WINAPI Tekken8UIReader_SetModule(HMODULE self);
extern "C" DWORD WINAPI Tekken8Accessibility_Start(LPVOID);

static DWORD WINAPI LoadAccessibility(LPVOID) {
    Sleep(500);

    static const WCHAR logName[] = {
        'T','e','k','k','e','n','8','A','c','c','e','s','s','_',
        'l','o','a','d','e','r','.','l','o','g',0
    };

    writeSiblingLog(g_self, logName,
        "OK: single dinput8.dll loaded. Accessibility and UI reader are integrated.\r\n");

    Tekken8Accessibility_SetModule(g_self);
    Tekken8UIReader_SetModule(g_self);

    DWORD r = Tekken8Accessibility_Start(0);
    if (r == 0)
        writeSiblingLogAppend(g_self, logName,
            "OK: integrated Tekken8Accessibility_Start returned success.\r\n");
    else
        logCode(g_self, logName,
            "ERROR: integrated Tekken8Accessibility_Start returned=", r);

    return r;
}

extern "C" __declspec(dllexport) HRESULT WINAPI DirectInput8Create(HINSTANCE hinst, DWORD version, const GUID* riid, LPVOID* out, LPVOID outer) {
    if (!ensureRealDInput8() || !g_DirectInput8Create) return (HRESULT)0x80004005L;
    return g_DirectInput8Create(hinst, version, riid, out, outer);
}
extern "C" __declspec(dllexport) HRESULT WINAPI DllCanUnloadNow(){if(!ensureRealDInput8()||!g_DllCanUnloadNow)return(HRESULT)0x80004005L;return g_DllCanUnloadNow();}
extern "C" __declspec(dllexport) HRESULT WINAPI DllGetClassObject(const GUID* c,const GUID* i,LPVOID* o){if(!ensureRealDInput8()||!g_DllGetClassObject)return(HRESULT)0x80004005L;return g_DllGetClassObject(c,i,o);}
extern "C" __declspec(dllexport) HRESULT WINAPI DllRegisterServer(){if(!ensureRealDInput8()||!g_DllRegisterServer)return(HRESULT)0x80004005L;return g_DllRegisterServer();}
extern "C" __declspec(dllexport) HRESULT WINAPI DllUnregisterServer(){if(!ensureRealDInput8()||!g_DllUnregisterServer)return(HRESULT)0x80004005L;return g_DllUnregisterServer();}
extern "C" __declspec(dllexport) const void* WINAPI GetdfDIJoystick(){if(!ensureRealDInput8()||!g_GetdfDIJoystick)return 0;return g_GetdfDIJoystick();}

extern "C" BOOL WINAPI DllMain(HINSTANCE self,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){
        g_self=(HMODULE)self; DisableThreadLibraryCalls((HMODULE)self);
        HANDLE h=CreateThread(0,0,LoadAccessibility,0,0,0); if(h)CloseHandle(h);
    }
    return TRUE;
}
