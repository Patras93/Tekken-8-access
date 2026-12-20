#include "winmini.h"

typedef long (WINAPI *PFN_nvdaController_testIfRunning)();
typedef long (WINAPI *PFN_nvdaController_speakText)(const WCHAR*);
typedef long (WINAPI *PFN_nvdaController_cancelSpeech)();
typedef void (WINAPI *PFN_Tolk_Load)();
typedef unsigned char (WINAPI *PFN_Tolk_Output)(const WCHAR*, unsigned char);

typedef void (WINAPI *PFN_UIReader_Log)(const char*);
struct UIReaderHostV169 {
    DWORD size;
    PFN_nvdaController_testIfRunning test;
    PFN_nvdaController_speakText speak;
    PFN_UIReader_Log log;
    PFN_nvdaController_cancelSpeech cancel;
};
static UIReaderHostV169 g_readerHost = { sizeof(UIReaderHostV169), 0, 0, 0, 0 };

static HMODULE g_self = 0;
static HMODULE g_nvda = 0;
static HMODULE g_tolk = 0;
static PFN_nvdaController_testIfRunning g_nvdaTest = 0;
static PFN_nvdaController_speakText g_nvdaSpeak = 0;
static PFN_nvdaController_cancelSpeech g_nvdaCancel = 0;
static PFN_Tolk_Load g_tolkLoad = 0;
static PFN_Tolk_Output g_tolkOutput = 0;

static const WCHAR kLogName[] = {'T','e','k','k','e','n','8','A','c','c','e','s','s','_','m','o','d','.','l','o','g',0};

static HMODULE loadSibling(const WCHAR* name, const char* label) {
    WCHAR path[1024];
    if (!siblingPath(g_self, path, 1024, name)) {
        writeSiblingLogAppend(g_self, kLogName, "ERROR: siblingPath failed.\r\n");
        return 0;
    }
    HMODULE h = LoadLibraryW(path);
    if (h) {
        writeSiblingLogAppend(g_self, kLogName, label);
    } else {
        logCode(g_self, kLogName, "LoadLibraryW failed, GetLastError=", GetLastError());
    }
    return h;
}

static BOOL tryNvdaOnce() {
    static const WCHAR n1[] = {'n','v','d','a','6','4','.','d','l','l',0};
    static const WCHAR n2[] = {'n','v','d','a','C','o','n','t','r','o','l','l','e','r','C','l','i','e','n','t','.','d','l','l',0};
    static const WCHAR n3[] = {'n','v','d','a','C','o','n','t','r','o','l','l','e','r','C','l','i','e','n','t','6','4','.','d','l','l',0};

    if (!g_nvda) {
        g_nvda = loadSibling(n1, "Loaded speech client: nvda64.dll\r\n");
        if (!g_nvda) g_nvda = loadSibling(n2, "Loaded speech client: nvdaControllerClient.dll\r\n");
        if (!g_nvda) g_nvda = loadSibling(n3, "Loaded speech client: nvdaControllerClient64.dll\r\n");
    }
    if (!g_nvda) return FALSE;

    if (!g_nvdaTest) g_nvdaTest = (PFN_nvdaController_testIfRunning)GetProcAddress(g_nvda, "nvdaController_testIfRunning");
    if (!g_nvdaSpeak) g_nvdaSpeak = (PFN_nvdaController_speakText)GetProcAddress(g_nvda, "nvdaController_speakText");
    if (!g_nvdaCancel) g_nvdaCancel = (PFN_nvdaController_cancelSpeech)GetProcAddress(g_nvda, "nvdaController_cancelSpeech");
    if (!g_nvdaTest || !g_nvdaSpeak) {
        writeSiblingLogAppend(g_self, kLogName, "ERROR: required NVDA exports missing.\r\n");
        return FALSE;
    }
    writeSiblingLogAppend(g_self, kLogName, "NVDA exports found.\r\n");

    long r = g_nvdaTest();
    logCode(g_self, kLogName, "nvdaController_testIfRunning=", (DWORD)r);
    return r == 0;
}

static BOOL tryTolk() {
    static const WCHAR tolkName[] = {'T','o','l','k','.','d','l','l',0};
    if (!g_tolk) g_tolk = loadSibling(tolkName, "Loaded Tolk.dll fallback.\r\n");
    if (!g_tolk) return FALSE;
    if (!g_tolkLoad) g_tolkLoad = (PFN_Tolk_Load)GetProcAddress(g_tolk, "Tolk_Load");
    if (!g_tolkOutput) g_tolkOutput = (PFN_Tolk_Output)GetProcAddress(g_tolk, "Tolk_Output");
    if (!g_tolkLoad || !g_tolkOutput) {
        writeSiblingLogAppend(g_self, kLogName, "ERROR: Tolk exports missing.\r\n");
        return FALSE;
    }
    g_tolkLoad();
    return TRUE;
}


static void WINAPI uiReaderHostLog(const char* text) {
    if (text) writeSiblingLogAppend(g_self, kLogName, text);
}

// SINGLE-DLL v1.7.9:
 // Tekken8UIReader is linked into this same dinput8.dll.
 // Reader is linked directly into this same module; no external reader DLL is used.
extern "C" DWORD WINAPI Tekken8UIReader_Start(LPVOID);
extern "C" DWORD WINAPI Tekken8UIReader_Run(LPVOID);

static BOOL g_uiReaderStarted = FALSE;

static void startUIReaderNonFatal() {
    // Refresh the host callbacks every time. The worker is intentionally
    // installed before the NVDA retry loop so early UI events are not missed;
    // once NVDA becomes available, a second call upgrades the already-running
    // reader with test+speak+cancel without creating a second worker thread.
    g_readerHost.test = g_nvdaTest;
    g_readerHost.speak = g_nvdaSpeak;
    g_readerHost.log = uiReaderHostLog;
    g_readerHost.cancel = g_nvdaCancel;

    writeSiblingLogAppend(g_self, kLogName,
        g_uiReaderStarted
            ? "UIReader: refreshing v1.8.104 host speech callbacks.\r\n"
            : "UIReader: SINGLE-DLL direct configuration of v1.8.104-preview Polaris exact-event reader.\r\n");

    DWORD rr = Tekken8UIReader_Start(&g_readerHost);
    logCode(g_self, kLogName, "UIReader: Tekken8UIReader_Start returned=", rr);

    if (rr != 0) {
        writeSiblingLogAppend(g_self, kLogName,
            "UIReader: direct configuration failed; base speech remains active.\r\n");
        return;
    }

    if (g_uiReaderStarted) {
        writeSiblingLogAppend(g_self, kLogName,
            g_nvdaCancel
                ? "UIReader: running worker upgraded with NVDA cancel callback.\r\n"
                : "UIReader: running worker refreshed; NVDA cancel export unavailable.\r\n");
        return;
    }

    writeSiblingLogAppend(g_self, kLogName,
        "UIReader: creating reader worker from inside dinput8.dll.\r\n");

    HANDLE h = CreateThread(0, 0, Tekken8UIReader_Run, 0, 0, 0);
    if (!h) {
        logCode(g_self, kLogName,
            "UIReader: SINGLE-DLL CreateThread failed, GetLastError=", GetLastError());
        return;
    }

    g_uiReaderStarted = TRUE;
    CloseHandle(h);
    writeSiblingLogAppend(g_self, kLogName,
        "UIReader: SINGLE-DLL worker thread created successfully.\r\n");
}
extern "C" void WINAPI Tekken8Accessibility_SetModule(HMODULE self) {
    g_self = self;
}

extern "C" DWORD WINAPI Tekken8Accessibility_Start(LPVOID) {
    // clear old log once at start
    writeSiblingLog(g_self, kLogName, "Tekken8Access v1.8.104-preview SINGLE dinput8 - STEAM BUILD 27234463 COMPATIBILITY\r\n");
    writeSiblingLogAppend(g_self, kLogName, "Tekken8Accessibility_Start called.\r\n");

    // Install the exact Polaris UI event channel immediately, before waiting for
    // a speech backend. This prevents OnCreateMenus from being missed during boot.
    startUIReaderNonFatal();

    for (int i = 0; i < 12; ++i) {
        logCode(g_self, kLogName, "NVDA attempt=", (DWORD)(i + 1));
        if (tryNvdaOnce()) {
            static const WCHAR msg[] = {'T','e','k','k','e','n',' ','8',' ','A','c','c','e','s','s',' ','l','o','a','d','e','d',0};
            long s = g_nvdaSpeak(msg);
            logCode(g_self, kLogName, "nvdaController_speakText=", (DWORD)s);
            if (s == 0) {
                writeSiblingLogAppend(g_self, kLogName, "SUCCESS: NVDA accepted speech.\r\n");
                startUIReaderNonFatal();
                return 0;
            }
            // do not abort immediately; retry after a transient RPC failure
        }
        Sleep(500);
    }

    writeSiblingLogAppend(g_self, kLogName, "Direct NVDA path failed. Trying Tolk fallback.\r\n");
    if (tryTolk()) {
        static const WCHAR msg2[] = {'T','e','k','k','e','n',' ','8',' ','A','c','c','e','s','s',' ','l','o','a','d','e','d',0};
        unsigned char ok = g_tolkOutput(msg2, 1);
        logCode(g_self, kLogName, "Tolk_Output=", (DWORD)ok);
        if (ok) {
            writeSiblingLogAppend(g_self, kLogName, "SUCCESS: Tolk accepted speech.\r\n");
            startUIReaderNonFatal();
            return 0;
        }
    }

    writeSiblingLogAppend(g_self, kLogName, "ERROR: all speech paths failed.\r\n");
    return 4;
}
