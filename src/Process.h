#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <psapi.h>
#include <cstring>
#include <cstdint>

namespace proc {

    inline HANDLE h = nullptr;
    inline DWORD pid = 0;
    inline uintptr_t modUnity = 0;
    inline bool writeEnabled = false;

    inline DWORD findPid() {
        const char* names[] = { "RobRun.exe", "ROB RUN.exe", "ROBRUN.exe", "RobRun-Win64-Shipping.exe" };
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
        if (snap == INVALID_HANDLE_VALUE) return 0;
        PROCESSENTRY32W pe{ sizeof(pe) };
        DWORD found = 0;
        if (Process32FirstW(snap, &pe)) do {
            char name[MAX_PATH]{};
            WideCharToMultiByte(CP_ACP, 0, pe.szExeFile, -1, name, MAX_PATH, nullptr, nullptr);
            for (auto n : names) if (!_stricmp(name, n)) { found = pe.th32ProcessID; break; }
        } while (!found && Process32NextW(snap, &pe));
        CloseHandle(snap);
        return found;
    }

    inline bool moduleOf(const char* wanted, uintptr_t& base) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
        if (snap == INVALID_HANDLE_VALUE) return false;
        MODULEENTRY32W me{ sizeof(me) };
        bool ok = false;
        if (Module32FirstW(snap, &me)) do {
            char name[MAX_PATH]{};
            WideCharToMultiByte(CP_ACP, 0, me.szModule, -1, name, MAX_PATH, nullptr, nullptr);
            if (!_stricmp(name, wanted)) { base = (uintptr_t)me.modBaseAddr; ok = true; break; }
        } while (Module32NextW(snap, &me));
        CloseHandle(snap);
        return ok;
    }

    inline bool attach() {
        pid = findPid();
        if (!pid) return false;
        h = OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
            PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (!h) return false;
        if (!moduleOf("UnityPlayer.dll", modUnity)) { CloseHandle(h); h = nullptr; return false; }
        return true;
    }

    inline void detach() { if (h) CloseHandle(h); h = nullptr; pid = 0; modUnity = 0; }

    template <typename T> inline T rd(uintptr_t a) {
        T v{};
        if (h) ReadProcessMemory(h, (LPCVOID)a, &v, sizeof(T), nullptr);
        return v;
    }

    template <typename T> inline bool wr(uintptr_t a, const T& v) {
        if (!h || !writeEnabled) return false;
        return WriteProcessMemory(h, (LPVOID)a, &v, sizeof(T), nullptr);
    }

    inline bool rdBuf(uintptr_t a, void* out, size_t n) {
        return h && ReadProcessMemory(h, (LPCVOID)a, out, n, nullptr);
    }

    inline bool alive() {
        if (!h) return false;
        DWORD c = 0;
        return GetExitCodeProcess(h, &c) && c == STILL_ACTIVE;
    }

    inline HWND gameWindow() {
        HWND w = nullptr;
        EnumWindows([](HWND hw, LPARAM lp) -> BOOL {
            DWORD p = 0; GetWindowThreadProcessId(hw, &p);
            if (p == proc::pid && IsWindowVisible(hw)) { *(HWND*)lp = hw; return FALSE; }
            return TRUE;
            }, (LPARAM)&w);
        return w;
    }

    inline bool isAdmin() {
        BOOL ok = FALSE; PSID id = nullptr;
        SID_IDENTIFIER_AUTHORITY nt = SECURITY_NT_AUTHORITY;
        if (AllocateAndInitializeSid(&nt, 2, SECURITY_BUILTIN_DOMAIN_RID,
            DOMAIN_ALIAS_RID_ADMINS, 0, 0, 0, 0, 0, 0, &id)) {
            CheckTokenMembership(nullptr, id, &ok);
            FreeSid(id);
        }
        return ok != FALSE;
    }

} // namespace proc