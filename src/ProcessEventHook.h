#pragma once
#include <windows.h>
#include <string.h>
#include "CoreUObject.h"
#include "SwtCheatsManager.h"

namespace ProcessEventHook {

    const DWORD TickInterval = 10;
    const SIZE_T PrologueSize = 6, JmpRel32Size = 5, StubSize = 0x1000, Trampoline = 0x40;
    const ULONG_PTR NearSearchStep = 0x10000;
    const int NearSearchSteps = 0x7000;
    static const BYTE GProcessEventPrologue[] = { 0x40, 0x55, 0x56, 0x57, 0x41, 0x54, 0x41, 0x55 };

    static DWORD GLastTickTime = 0;
    static bool GInTick = false;

    static void ProcessEvent(void* Object, void* Function, void* Parms) {
        if (!GInTick && GetTickCount() - GLastTickTime >= TickInterval && GetWindowThreadProcessId(GetForegroundWindow(), NULL) == GetCurrentThreadId()) {
            GLastTickTime = GetTickCount();
            GInTick = true;
            SwtCheatsManager::Tick();
            GInTick = false;
        }
        CoreUObject::GProcessEvent(Object, Function, Parms);
    }

    static BYTE* AllocateNear(BYTE* Target) {
        ULONG_PTR Base = (ULONG_PTR)Target & ~(NearSearchStep - 1);
        for (int i = 1; i < NearSearchSteps; i++) {
            void* Block = VirtualAlloc((void*)(Base - i * NearSearchStep), StubSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (Block == NULL) Block = VirtualAlloc((void*)(Base + i * NearSearchStep), StubSize, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
            if (Block != NULL) return (BYTE*)Block;
        }
        return NULL;
    }

    static void WriteJmpAbs(BYTE* At, const void* To) {
        static const BYTE JmpAbs[] = { 0xFF, 0x25, 0, 0, 0, 0 };
        memcpy(At, JmpAbs, sizeof(JmpAbs));
        memcpy(At + sizeof(JmpAbs), &To, sizeof(To));
    }

    static bool Install() {
        BYTE* Target = (BYTE*)CoreUObject::GetProcessEvent();
        if (Target == NULL) return false;
        bool bChained = Target[0] == 0xE9;
        if (!bChained && memcmp(Target, GProcessEventPrologue, sizeof(GProcessEventPrologue)) != 0) return false;
        BYTE* Stub = AllocateNear(Target);
        if (Stub == NULL) return false;
        WriteJmpAbs(Stub, (const void*)ProcessEvent);
        if (bChained) {
            WriteJmpAbs(Stub + Trampoline, Target + JmpRel32Size + *(LONG*)(Target + 1));
        } else {
            memcpy(Stub + Trampoline, Target, PrologueSize);
            WriteJmpAbs(Stub + Trampoline + PrologueSize, Target + PrologueSize);
        }
        FlushInstructionCache(GetCurrentProcess(), Stub, StubSize);
        CoreUObject::GProcessEvent = (CoreUObject::ProcessEventFn)(Stub + Trampoline);
        LONG64 Patch = *(LONG64*)Target;
        LONG Relative = (LONG)(Stub - (Target + JmpRel32Size));
        ((BYTE*)&Patch)[0] = 0xE9;
        memcpy((BYTE*)&Patch + 1, &Relative, sizeof(Relative));
        DWORD OldProtect = 0;
        if (!VirtualProtect(Target, sizeof(Patch), PAGE_EXECUTE_READWRITE, &OldProtect)) return false;
        InterlockedExchange64((volatile LONG64*)Target, Patch);
        VirtualProtect(Target, sizeof(Patch), OldProtect, &OldProtect);
        FlushInstructionCache(GetCurrentProcess(), Target, sizeof(Patch));
        return true;
    }

}
