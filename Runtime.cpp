/*
 * Part of this code is derived from the CivilizationVI_CommunityExtension project.
 * The original framework has been simplified and modified to implement
 * specifically the Canal Hill placement patch.
 *
 * Original project source: https://github.com/Wild-W/CivilizationVI_CommunityExtension
 * Licensed under AGPL-3.0.
 */
// Runtime.cpp
#include "Runtime.h"

#include <cwchar>

namespace Runtime {
    HMODULE LoadGameCore() {
        // Resolve from Base\Binaries\Win64Steam, independent of the working directory.
        wchar_t path[32768];
        DWORD length = GetModuleFileNameW(nullptr, path, _countof(path));
        if (!length || length >= _countof(path)) return nullptr;
        constexpr wchar_t suffix[] =
            L"\\..\\..\\..\\DLC\\Expansion2\\Binaries\\Win64\\GameCore_XP2_FinalRelease.dll";
        wchar_t* end = wcsrchr(path, L'\\');
        if (!end || (end - path) + _countof(suffix) > _countof(path)) return nullptr;
        wmemcpy(end, suffix, _countof(suffix));
        return LoadLibraryW(path);
    }
}
