
#pragma once
#define WIN32_LEAN_AND_MEAN
#define WINAPI __stdcall
#define CALLBACK __stdcall
#define DLL_PROCESS_DETACH 0
#define DLL_PROCESS_ATTACH 1
#define TRUE 1
#define FALSE 0
#define MAX_PATH 260
#define GENERIC_READ 0x80000000UL
#define GENERIC_WRITE 0x40000000UL
#define FILE_APPEND_DATA 0x00000004UL
#define FILE_SHARE_READ 0x00000001UL
#define FILE_SHARE_WRITE 0x00000002UL
#define CREATE_ALWAYS 2UL
#define OPEN_EXISTING 3UL
#define OPEN_ALWAYS 4UL
#define FILE_ATTRIBUTE_NORMAL 0x00000080UL
#define INVALID_FILE_SIZE 0xFFFFFFFFUL
#define HEAP_ZERO_MEMORY 0x00000008UL
#define MEM_COMMIT 0x00001000UL
#define MEM_RESERVE 0x00002000UL
#define MEM_RELEASE 0x00008000UL
#define PAGE_EXECUTE_READ 0x20UL
#define PAGE_EXECUTE_READWRITE 0x40UL

extern "C" {
typedef void* HANDLE;
typedef void* HMODULE;
typedef void* HINSTANCE;
typedef void* HRSRC;
typedef void* HGLOBAL;
typedef void* LPVOID;
typedef const void* LPCVOID;
typedef unsigned long DWORD;
typedef unsigned long ULONG;
typedef unsigned long long ULONGLONG;
typedef unsigned long long SIZE_T;
typedef long HRESULT;
typedef int BOOL;
typedef unsigned short WCHAR;
typedef const WCHAR* LPCWSTR;
typedef void* FARPROC;
typedef DWORD (WINAPI *LPTHREAD_START_ROUTINE)(LPVOID);

struct GUID {
    unsigned long Data1;
    unsigned short Data2;
    unsigned short Data3;
    unsigned char Data4[8];
};

__declspec(dllimport) HMODULE WINAPI LoadLibraryW(LPCWSTR);
__declspec(dllimport) BOOL WINAPI FreeLibrary(HMODULE);
__declspec(dllimport) FARPROC WINAPI GetProcAddress(HMODULE, const char*);
__declspec(dllimport) unsigned int WINAPI GetSystemDirectoryW(WCHAR*, unsigned int);
__declspec(dllimport) DWORD WINAPI GetModuleFileNameW(HMODULE, WCHAR*, DWORD);
__declspec(dllimport) HMODULE WINAPI GetModuleHandleW(LPCWSTR);
__declspec(dllimport) BOOL WINAPI DisableThreadLibraryCalls(HMODULE);
__declspec(dllimport) HANDLE WINAPI CreateThread(LPVOID, unsigned long long, LPTHREAD_START_ROUTINE, LPVOID, DWORD, DWORD*);
__declspec(dllimport) BOOL WINAPI CloseHandle(HANDLE);
__declspec(dllimport) void WINAPI Sleep(DWORD);
__declspec(dllimport) DWORD WINAPI GetLastError();
__declspec(dllimport) HANDLE WINAPI CreateFileW(LPCWSTR, DWORD, DWORD, LPVOID, DWORD, DWORD, HANDLE);
__declspec(dllimport) BOOL WINAPI ReadFile(HANDLE, LPVOID, DWORD, DWORD*, LPVOID);
__declspec(dllimport) BOOL WINAPI WriteFile(HANDLE, LPCVOID, DWORD, DWORD*, LPVOID);
__declspec(dllimport) DWORD WINAPI GetFileSize(HANDLE, DWORD*);
__declspec(dllimport) HANDLE WINAPI GetProcessHeap();
__declspec(dllimport) LPVOID WINAPI HeapAlloc(HANDLE, DWORD, SIZE_T);
__declspec(dllimport) BOOL WINAPI HeapFree(HANDLE, DWORD, LPVOID);
__declspec(dllimport) DWORD WINAPI GetPrivateProfileStringW(LPCWSTR, LPCWSTR, LPCWSTR, WCHAR*, DWORD, LPCWSTR);
__declspec(dllimport) HRSRC WINAPI FindResourceW(HMODULE, LPCWSTR, LPCWSTR);
__declspec(dllimport) HGLOBAL WINAPI LoadResource(HMODULE, HRSRC);
__declspec(dllimport) DWORD WINAPI SizeofResource(HMODULE, HRSRC);
__declspec(dllimport) LPVOID WINAPI LockResource(HGLOBAL);
__declspec(dllimport) LPVOID WINAPI VirtualAlloc(LPVOID, SIZE_T, DWORD, DWORD);
__declspec(dllimport) BOOL WINAPI VirtualFree(LPVOID, SIZE_T, DWORD);
__declspec(dllimport) BOOL WINAPI VirtualProtect(LPVOID, SIZE_T, DWORD, DWORD*);
__declspec(dllimport) HANDLE WINAPI GetCurrentProcess();
__declspec(dllimport) BOOL WINAPI FlushInstructionCache(HANDLE, LPCVOID, SIZE_T);
}

static inline unsigned int wlen16(const WCHAR* s) {
    unsigned int n = 0;
    if (!s) return 0;
    while (s[n]) ++n;
    return n;
}
static inline BOOL wappend16(WCHAR* dst, unsigned int cap, const WCHAR* src) {
    unsigned int d = wlen16(dst), i = 0;
    if (d >= cap) return FALSE;
    while (src[i]) {
        if (d + i + 1 >= cap) return FALSE;
        dst[d + i] = src[i];
        ++i;
    }
    dst[d + i] = 0;
    return TRUE;
}
static inline BOOL siblingPath(HMODULE self, WCHAR* out, unsigned int cap, const WCHAR* filename) {
    if (!out || cap < 8) return FALSE;
    DWORD n = GetModuleFileNameW(self, out, cap);
    if (!n || n >= cap) return FALSE;
    int last = -1;
    for (unsigned int i = 0; i < n; ++i) if (out[i]=='\\'||out[i]=='/') last=(int)i;
    unsigned int pos = last >= 0 ? (unsigned int)last + 1 : 0;
    out[pos] = 0;
    return wappend16(out, cap, filename);
}
static inline unsigned int alen8(const char* s) {
    unsigned int n=0; if(!s)return 0; while(s[n])++n; return n;
}
static inline void writeSiblingLog(HMODULE self,const WCHAR* fileName,const char* text){
    WCHAR path[1024];
    if(!siblingPath(self,path,1024,fileName))return;
    HANDLE h=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ|FILE_SHARE_WRITE,0,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if((long long)h==-1)return;
    DWORD written=0; WriteFile(h,text,(DWORD)alen8(text),&written,0); CloseHandle(h);
}
static inline void writeSiblingLogAppend(HMODULE self,const WCHAR* fileName,const char* text){
    WCHAR path[1024];
    if(!siblingPath(self,path,1024,fileName))return;
    HANDLE h=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,0,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,0);
    if((long long)h==-1)return;
    DWORD written=0; WriteFile(h,text,(DWORD)alen8(text),&written,0); CloseHandle(h);
}
static inline unsigned int u32toa10(DWORD v,char* out,unsigned int cap){
    if(!out||cap<2)return 0; char tmp[16];unsigned int n=0;
    do{tmp[n++]=(char)('0'+(v%10));v/=10;}while(v&&n<15);
    if(n+1>cap)return 0; for(unsigned int i=0;i<n;++i)out[i]=tmp[n-1-i];out[n]=0;return n;
}
static inline void logCode(HMODULE self,const WCHAR* fileName,const char* prefix,DWORD code){
    char buf[192];unsigned int p=0;
    while(prefix&&*prefix&&p+1<sizeof(buf))buf[p++]=*prefix++;
    char num[16];u32toa10(code,num,16);
    for(unsigned int i=0;num[i]&&p+1<sizeof(buf);++i)buf[p++]=num[i];
    if(p+2<sizeof(buf)){buf[p++]='\r';buf[p++]='\n';}buf[p]=0;
    writeSiblingLogAppend(self,fileName,buf);
}

extern "C" {
struct ExtendedLock {void* ptr;};
__declspec(dllimport) void WINAPI AcquireSRWLockExclusive(ExtendedLock*);
__declspec(dllimport) void WINAPI ReleaseSRWLockExclusive(ExtendedLock*);
__declspec(dllimport) ULONGLONG WINAPI GetTickCount64();
}
