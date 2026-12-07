#pragma once
#include <windows.h>
#include "CoreUObject.h"
#include "WrcDevCodesConfig.h"
#include "SwtCheatsManager.h"
#include "ProcessEventHook.h"

static DWORD WINAPI Start(LPVOID Module) {
    CreateMutexA(NULL, FALSE, "WarriorCatsDevCodes_Loaded");
    if (GetLastError() == ERROR_ALREADY_EXISTS) return 0;
    WrcDevCodesConfig::Load((HMODULE)Module);
    for (int Tries = 0; !CoreUObject::Init() || !SwtCheatsManager::Init(); Tries++) {
        if (Tries == 1200) {
            MessageBoxA(NULL, "Could not find the game's cheats manager. This game version is not supported.", "WarriorCatsDevCodes", MB_ICONWARNING);
            return 0;
        }
        Sleep(500);
    }
    if (!ProcessEventHook::Install()) MessageBoxA(NULL, "Could not hook the game. This game version is not supported.", "WarriorCatsDevCodes", MB_ICONWARNING);
    return 0;
}

BOOL APIENTRY DllMain(HMODULE Module, DWORD Reason, LPVOID) {
    if (Reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(Module);
        CloseHandle(CreateThread(NULL, 0, Start, Module, 0, NULL));
    }
    return TRUE;
}
