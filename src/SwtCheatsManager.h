#pragma once
#include <windows.h>
#include <xinput.h>
#include <string.h>
#include "CoreUObject.h"
#include "WrcDevCodesConfig.h"

#pragma comment(lib, "xinput.lib")

enum ECommands {
    NoCommand, Button_Up, Button_Down, Button_Right, Button_Left, Button_A, Button_B, Button_X, Button_Y,
    Button_ShoulderL, Button_ShoulderR, Button_TriggerL, Button_TriggerR, Button_StickL, Button_StickR,
    Button_Select = 23, Button_Start = 24
};

enum ESwtCheatsEnableType {
    Dlc1Unlocked = 32, Dlc2Unlocked = 64
};

namespace SwtCheatsManager {

    const SIZE_T EnabledMode = 0xF0, KonamiCodeTimeThreshold = 0xF4, KonamiCodesMap = 0xF8, KeyCheatsMap = 0x148;
    const SIZE_T TSet_AllocationFlagsInline = 0x10, TSet_AllocationFlagsSecondary = 0x20, TSet_ElementSize = 0x28;
    const SIZE_T KonamiCode_KeySequence = 0x08, KeyCheat_Value = 0x18, VTable_ExecuteCheat = 0x82;
    const int MaxKonamiCodes = 48, MaxKeySequence = 16, MaxKeyCheats = 32;
    const DWORD FindInterval = 1000, XUserRescanInterval = 1000;

    struct FKonamiCodeStruct {
        ULONGLONG GameplayTag;
        BYTE KeySequence[MaxKeySequence];
        int Num, Index;
    };

    struct FKeyCheat {
        ULONGLONG GameplayTag;
        int VirtualKey;
        bool bDown;
    };

    static const struct { const char* Name; BYTE Command; WORD Button; } GCommands[] = {
        { "Up", Button_Up, XINPUT_GAMEPAD_DPAD_UP }, { "Down", Button_Down, XINPUT_GAMEPAD_DPAD_DOWN },
        { "Right", Button_Right, XINPUT_GAMEPAD_DPAD_RIGHT }, { "Left", Button_Left, XINPUT_GAMEPAD_DPAD_LEFT },
        { "A", Button_A, XINPUT_GAMEPAD_A }, { "B", Button_B, XINPUT_GAMEPAD_B }, { "X", Button_X, XINPUT_GAMEPAD_X }, { "Y", Button_Y, XINPUT_GAMEPAD_Y },
        { "LB", Button_ShoulderL, XINPUT_GAMEPAD_LEFT_SHOULDER }, { "RB", Button_ShoulderR, XINPUT_GAMEPAD_RIGHT_SHOULDER },
        { "LS", Button_StickL, XINPUT_GAMEPAD_LEFT_THUMB }, { "RS", Button_StickR, XINPUT_GAMEPAD_RIGHT_THUMB },
        { "Back", Button_Select, XINPUT_GAMEPAD_BACK }, { "Start", Button_Start, XINPUT_GAMEPAD_START },
        { "LT", Button_TriggerL, 0 }, { "RT", Button_TriggerR, 0 }, { "Cross", Button_A, 0 }, { "Circle", Button_B, 0 },
        { "Square", Button_X, 0 }, { "Triangle", Button_Y, 0 }, { "L1", Button_ShoulderL, 0 }, { "R1", Button_ShoulderR, 0 },
        { "L2", Button_TriggerL, 0 }, { "R2", Button_TriggerR, 0 }, { "L3", Button_StickL, 0 }, { "R3", Button_StickR, 0 },
        { "Select", Button_Select, 0 }, { "View", Button_Select, 0 }, { "Share", Button_Select, 0 },
        { "Menu", Button_Start, 0 }, { "Options", Button_Start, 0 }
    };
    const int NumCommands = sizeof(GCommands) / sizeof(GCommands[0]);

    static void* GCheatsManagerClass = NULL;
    static void* GCheatsManager = NULL;
    static int GCheatsManagerID = 0;
    static DWORD GLastFindTime = 0, GLastCommandTime = 0, GPreviousCommands = 0;
    static FKonamiCodeStruct GKonamiCodes[MaxKonamiCodes];
    static int GNumKonamiCodes = 0;
    static FKeyCheat GKeyCheats[MaxKeyCheats];
    static int GNumKeyCheats = 0;
    static bool GXUserConnected[XUSER_MAX_COUNT];
    static DWORD GXUserCheckTime[XUSER_MAX_COUNT];

    static BYTE FindCommand(const char* Name) {
        for (int i = 0; i < NumCommands; i++) if (_stricmp(Name, GCommands[i].Name) == 0) return GCommands[i].Command;
        return NoCommand;
    }

    static int ParseKeySequence(const char* Text, BYTE* KeySequence) {
        char Buffer[160];
        strncpy(Buffer, Text, sizeof(Buffer) - 1);
        Buffer[sizeof(Buffer) - 1] = 0;
        int Num = 0;
        for (char* Token = strtok(Buffer, ", "); Token != NULL && Num < MaxKeySequence; Token = strtok(NULL, ", ")) {
            if ((KeySequence[Num++] = FindCommand(Token)) == NoCommand) return 0;
        }
        return Num;
    }

    static bool IsAllocated(const BYTE* Map, int Index) {
        const BYTE* Secondary = CoreUObject::Read<const BYTE*>(Map, TSet_AllocationFlagsSecondary);
        DWORD Word = CoreUObject::Read<DWORD>(Secondary != NULL ? Secondary : Map + TSet_AllocationFlagsInline, (Index / 32) * sizeof(DWORD));
        return (Word & (1u << (Index % 32))) != 0;
    }

    static void LoadKonamiCodes() {
        const BYTE* Map = (const BYTE*)GCheatsManager + KonamiCodesMap;
        const BYTE* Elements = CoreUObject::Read<const BYTE*>(Map, 0);
        memset(GKonamiCodes, 0, sizeof(GKonamiCodes));
        GNumKonamiCodes = 0;
        for (int i = 0, Num = CoreUObject::Read<int>(Map, sizeof(void*)); i < Num && GNumKonamiCodes < MaxKonamiCodes; i++) {
            const BYTE* Element = Elements + i * TSet_ElementSize;
            const BYTE* KeySequence = CoreUObject::Read<const BYTE*>(Element, KonamiCode_KeySequence);
            int SequenceNum = CoreUObject::Read<int>(Element, KonamiCode_KeySequence + sizeof(void*));
            if (!IsAllocated(Map, i) || KeySequence == NULL || SequenceNum <= 0 || SequenceNum > MaxKeySequence) continue;
            FKonamiCodeStruct* Code = &GKonamiCodes[GNumKonamiCodes++];
            Code->GameplayTag = CoreUObject::Read<ULONGLONG>(Element, 0);
            Code->Num = SequenceNum;
            for (int j = 0; j < SequenceNum; j++) Code->KeySequence[j] = CoreUObject::Read<BYTE>(KeySequence, j);
        }
        for (int i = 0; i < WrcDevCodesConfig::NumExtraKonamiCodes && GNumKonamiCodes < MaxKonamiCodes; i++) {
            int Tag = CoreUObject::FNameFind(WrcDevCodesConfig::ExtraKonamiCodes[i].GameplayTag);
            FKonamiCodeStruct* Code = &GKonamiCodes[GNumKonamiCodes];
            Code->GameplayTag = (DWORD)Tag;
            Code->Num = ParseKeySequence(WrcDevCodesConfig::ExtraKonamiCodes[i].KeySequence, Code->KeySequence);
            if (Tag >= 0 && Code->Num > 0) GNumKonamiCodes++;
        }
    }

    static void LoadKeyCheats() {
        static const char* Digits[] = { "Zero", "One", "Two", "Three", "Four", "Five", "Six", "Seven", "Eight", "Nine" };
        const BYTE* Map = (const BYTE*)GCheatsManager + KeyCheatsMap;
        const BYTE* Elements = CoreUObject::Read<const BYTE*>(Map, 0);
        GNumKeyCheats = 0;
        for (int i = 0, Num = CoreUObject::Read<int>(Map, sizeof(void*)); i < Num && GNumKeyCheats < MaxKeyCheats; i++) {
            const BYTE* Element = Elements + i * TSet_ElementSize;
            const BYTE* Key = CoreUObject::FNameEntry(CoreUObject::Read<DWORD>(Element, 0));
            for (int Digit = 0; Digit < 10 && IsAllocated(Map, i); Digit++) {
                if (!CoreUObject::FNameEntryEquals(Key, Digits[Digit])) continue;
                FKeyCheat Cheat = { CoreUObject::Read<ULONGLONG>(Element, KeyCheat_Value), '0' + Digit, true };
                GKeyCheats[GNumKeyCheats++] = Cheat;
                break;
            }
        }
    }

    static bool FindCheatsManager() {
        for (int i = 0, Num = CoreUObject::GetObjectArrayNum(); i < Num; i++) {
            void* Object = CoreUObject::IndexToObject(i);
            if (Object == NULL || (CoreUObject::Read<DWORD>(Object, CoreUObject::UObject_ObjectFlags) & CoreUObject::RF_Unusable) != 0) continue;
            if (!CoreUObject::IsA(Object, GCheatsManagerClass)) continue;
            GCheatsManager = Object;
            GCheatsManagerID = CoreUObject::Read<int>(Object, CoreUObject::UObject_InternalIndex);
            return true;
        }
        return false;
    }

    static DWORD GetPressedCommands() {
        DWORD Commands = 0, Now = GetTickCount();
        for (DWORD User = 0; User < XUSER_MAX_COUNT; User++) {
            if (!GXUserConnected[User] && Now - GXUserCheckTime[User] < XUserRescanInterval) continue;
            XINPUT_STATE State = {};
            GXUserCheckTime[User] = Now;
            GXUserConnected[User] = XInputGetState(User, &State) == ERROR_SUCCESS;
            if (!GXUserConnected[User]) continue;
            for (int i = 0; i < NumCommands; i++) if (State.Gamepad.wButtons & GCommands[i].Button) Commands |= 1u << GCommands[i].Command;
            if (State.Gamepad.bLeftTrigger >= 128) Commands |= 1u << Button_TriggerL;
            if (State.Gamepad.bRightTrigger >= 128) Commands |= 1u << Button_TriggerR;
        }
        return Commands;
    }

    static void ExecuteCheat(ULONGLONG GameplayTag) {
        typedef void (*ExecuteCheatFn)(void* CheatsManager, const ULONGLONG* GameplayTag);
        if (WrcDevCodesConfig::bBeep) MessageBeep(MB_OK);
        void** VTable = CoreUObject::Read<void**>(GCheatsManager, 0);
        ExecuteCheatFn Execute = CoreUObject::Read<ExecuteCheatFn>(VTable, VTable_ExecuteCheat * sizeof(void*));
        if (Execute == NULL) return;
        __try { Execute(GCheatsManager, &GameplayTag); }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    static void OnCommandPressed(BYTE Command) {
        float Seconds = WrcDevCodesConfig::KonamiCodeTimeThreshold;
        if (Seconds <= 0.0f) Seconds = CoreUObject::Read<float>(GCheatsManager, KonamiCodeTimeThreshold);
        DWORD Now = GetTickCount();
        bool bExpired = Now - GLastCommandTime > (DWORD)(Seconds * 1000.0f);
        GLastCommandTime = Now;
        for (int i = 0; i < GNumKonamiCodes; i++) {
            FKonamiCodeStruct* Code = &GKonamiCodes[i];
            if (bExpired) Code->Index = 0;
            if (Code->KeySequence[Code->Index] == Command) Code->Index++;
            else Code->Index = Code->KeySequence[0] == Command ? 1 : 0;
            if (Code->Index < Code->Num) continue;
            for (int j = 0; j < GNumKonamiCodes; j++) GKonamiCodes[j].Index = 0;
            ExecuteCheat(Code->GameplayTag);
            return;
        }
    }

    static bool Init() {
        GCheatsManagerClass = CoreUObject::StaticFindObject("Class", "SwtCheatsManager");
        return GCheatsManagerClass != NULL;
    }

    static void Tick() {
        DWORD Now = GetTickCount();
        if (!CoreUObject::IsStillAlive(GCheatsManager, GCheatsManagerID, GCheatsManagerClass)) {
            GCheatsManager = NULL;
            if (Now - GLastFindTime < FindInterval) return;
            GLastFindTime = Now;
            if (!FindCheatsManager()) return;
            LoadKonamiCodes();
            LoadKeyCheats();
        }
        BYTE* Mode = (BYTE*)GCheatsManager + EnabledMode;
        if (*Mode & (Dlc1Unlocked | Dlc2Unlocked)) *Mode &= (BYTE)~(Dlc1Unlocked | Dlc2Unlocked);
        if (WrcDevCodesConfig::bPadCodes) {
            DWORD Commands = GetPressedCommands();
            DWORD Pressed = Commands & ~GPreviousCommands;
            GPreviousCommands = Commands;
            for (int Command = 1; Command <= Button_Start && Pressed != 0; Command++) {
                if (Pressed & (1u << Command)) OnCommandPressed((BYTE)Command);
            }
        }
        for (int i = 0; WrcDevCodesConfig::bKeyCheats && i < GNumKeyCheats; i++) {
            bool bDown = (GetAsyncKeyState(GKeyCheats[i].VirtualKey) & 0x8000) != 0;
            if (bDown && !GKeyCheats[i].bDown) ExecuteCheat(GKeyCheats[i].GameplayTag);
            GKeyCheats[i].bDown = bDown;
        }
    }

}
