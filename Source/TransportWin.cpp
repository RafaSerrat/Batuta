// 1.73: the shared block between Batuta and Synthfonia on Windows (a named mapping, kept open while the app runs)
#if defined(_WIN32)
#ifndef NOMINMAX
 #define NOMINMAX
#endif
#include <windows.h>
namespace sdl {
void* openSharedBlockWin(const wchar_t* name, unsigned long size) {
    HANDLE h = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0, (DWORD) size, name);
    if (h == nullptr) return nullptr;
    void* mem = MapViewOfFile(h, FILE_MAP_ALL_ACCESS, 0, 0, size);
    if (mem == nullptr) CloseHandle(h);
    return mem;   // a new mapping starts zeroed
}
}
#endif
