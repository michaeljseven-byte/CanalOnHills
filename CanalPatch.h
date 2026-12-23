#pragma once
#include <windows.h>
#include <cstring>

namespace Canal {
constexpr size_t width = 6;
struct Signature {
    BYTE before[10]; // preceding branch, mov rcx, call rel32 (skip displacement)
    BYTE jump[width];
    BYTE after[8];
};

constexpr Signature normal = {
    {0x0f,0x82,0xb6,2,0,0,0x48,0x8b,0xce,0xe8},
    {0x0f,0x85,0xa6,2,0,0},
    {0x48,0x8b,6,0x48,0x8b,0xce,0x4c,0x89}
};
constexpr Signature wonder = {
    {0x0f,0x85,0x22,6,0,0,0x49,0x8b,0xcc,0xe8},
    {0x0f,0x85,0x12,6,0,0},
    {0x48,0x89,0x7c,0x24,0x38,0x4c,0x89,0x6c}
};

inline bool matches(const BYTE* p, const Signature& sig) {
    return p[-2] == 0x84 && p[-1] == 0xc0 &&
        !memcmp(p, sig.jump, width) &&
        !memcmp(p - 16, sig.before, sizeof sig.before) &&
        !memcmp(p + width, sig.after, sizeof sig.after);
}

inline size_t callee(const BYTE* p, const BYTE* start) {
    INT32 displacement;
    memcpy(&displacement, p - 6, sizeof displacement);
    return (p - start - 2) + displacement;
}

struct Sites { BYTE* general; BYTE* panama; };

inline Sites locate(BYTE* start, size_t length) {
    Sites sites = {};
    for (size_t i = 16; i + width + sizeof normal.after <= length; ++i) {
        BYTE* p = start + i;
        if (*p != 0x0f) continue;
        if (matches(p, normal)) {
            if (sites.general) return {};
            sites.general = p;
        } else if (matches(p, wonder)) {
            if (sites.panama) return {};
            sites.panama = p;
        }
    }
    if (!sites.general || !sites.panama ||
        callee(sites.general, start) >= length ||
        callee(sites.general, start) != callee(sites.panama, start)) return {};
    return sites;
}

inline bool patch(BYTE* start, size_t length) {
    const Sites s = locate(start, length);
    if (!s.general) return false;
    DWORD first, second, unused;
    if (!VirtualProtect(s.general, width, PAGE_EXECUTE_READWRITE, &first)) return false;
    bool ok = false;
    if (VirtualProtect(s.panama, width, PAGE_EXECUTE_READWRITE, &second)) {
        if (matches(s.general, normal) && matches(s.panama, wonder)) {
            memset(s.general, 0x90, width);
            memset(s.panama, 0x90, width);
            ok = FlushInstructionCache(GetCurrentProcess(), s.general, width) &&
                 FlushInstructionCache(GetCurrentProcess(), s.panama, width);
            if (!ok) {
                memcpy(s.general, normal.jump, width);
                memcpy(s.panama, wonder.jump, width);
                FlushInstructionCache(GetCurrentProcess(), start, length);
            }
        }
        VirtualProtect(s.panama, width, second, &unused);
    }
    VirtualProtect(s.general, width, first, &unused);
    return ok;
}

inline bool apply(HMODULE module) {
    auto base = reinterpret_cast<BYTE*>(module);
    auto dos = reinterpret_cast<IMAGE_DOS_HEADER*>(base);
    if (!base || dos->e_magic != IMAGE_DOS_SIGNATURE) return false;
    auto nt = reinterpret_cast<IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
    if (nt->Signature != IMAGE_NT_SIGNATURE ||
        nt->FileHeader.Machine != IMAGE_FILE_MACHINE_AMD64) return false;
    auto section = IMAGE_FIRST_SECTION(nt);
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section) {
        if (memcmp(section->Name, ".text\0\0", 8)) continue;
        const DWORD size = nt->OptionalHeader.SizeOfImage;
        const DWORD offset = section->VirtualAddress;
        const DWORD length = section->Misc.VirtualSize;
        return (section->Characteristics & IMAGE_SCN_MEM_EXECUTE) &&
            (section->Characteristics & IMAGE_SCN_MEM_READ) &&
            offset < size && length <= size - offset && patch(base + offset, length);
    }
    return false;
}
}
