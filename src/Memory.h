#pragma once
#include <windows.h>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace mem {

    inline bool parse(const char* sig, std::vector<uint8_t>& bytes, std::vector<uint8_t>& mask) {
        for (const char* p = sig; *p; ) {
            if (*p == ' ') { ++p; continue; }
            if (*p == '?') { bytes.push_back(0); mask.push_back(0); ++p; if (*p == '?') ++p; continue; }
            auto hex = [](char c) -> int {
                if (c >= '0' && c <= '9') return c - '0';
                if (c >= 'a' && c <= 'f') return c - 'a' + 10;
                if (c >= 'A' && c <= 'F') return c - 'A' + 10;
                return -1;
                };
            int hi = hex(*p); if (hi < 0) return false; ++p;
            int lo = hex(*p); if (lo < 0) return false; ++p;
            bytes.push_back((uint8_t)((hi << 4) | lo)); mask.push_back(1);
        }
        return bytes.size() >= 5;
    }

    inline uintptr_t scan(HANDLE h, uintptr_t base, size_t size, const char* sig) {
        if (!h) return 0;
        std::vector<uint8_t> pat, mask;
        if (!parse(sig, pat, mask)) return 0;
        const size_t n = pat.size();
        if (size < n) return 0;
        std::vector<uint8_t> buf(1 << 20);
        for (size_t off = 0; off + n <= size; ) {
            size_t chunk = std::min(buf.size(), size - off);
            if (!ReadProcessMemory(h, (LPCVOID)(base + off), buf.data(), chunk, nullptr)) { off += chunk; continue; }
            for (size_t i = 0; i + n <= chunk; ++i) {
                bool ok = true;
                for (size_t j = 0; j < n; ++j)
                    if (mask[j] && buf[i + j] != pat[j]) { ok = false; break; }
                if (ok) return base + off + i;
            }
            off += chunk - (n - 1);
        }
        return 0;
    }

    inline uintptr_t rip(HANDLE h, uintptr_t addr, size_t instrLen, size_t dispOff) {
        if (!addr || !h) return 0;
        int32_t disp = 0;
        ReadProcessMemory(h, (LPCVOID)(addr + dispOff), &disp, sizeof(disp), nullptr);
        return addr + instrLen + disp;
    }

} // namespace mem