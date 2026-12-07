#pragma once
#include <windows.h>
#include <string.h>

namespace CoreUObject {

    const SIZE_T GNamesRva = 0xA512840, GUObjectArrayRva = 0xA5E08D0;
    const SIZE_T FNamePool_CurrentBlock = 0x08, FNamePool_CurrentByteCursor = 0x0C, FNamePool_Blocks = 0x10;
    const DWORD FNamePool_BlockBytes = 0x20000, FNameEntryHeader_bIsWide = 1, FNameEntryHeader_LenShift = 6;
    const SIZE_T FUObjectArray_Objects = 0x10, FUObjectArray_NumElements = 0x24, FUObjectItem_Size = 0x18, FUObjectItem_Object = 0x08;
    const int FUObjectArray_ElementsPerChunk = 0x10000;
    const SIZE_T UObject_ObjectFlags = 0x08, UObject_InternalIndex = 0x0C, UObject_ClassPrivate = 0x10, UObject_NamePrivate = 0x18, UObject_NameNumber = 0x1C;
    const SIZE_T UStruct_SuperStruct = 0x40, UObject_ProcessEventSlot = 0x4C;

    enum EObjectFlags {
        RF_ClassDefaultObject = 0x10, RF_ArchetypeObject = 0x20, RF_BeginDestroyed = 0x8000,
        RF_FinishDestroyed = 0x10000, RF_MirroredGarbage = 0x40000000
    };
    const DWORD RF_Dying = RF_BeginDestroyed | RF_FinishDestroyed | RF_MirroredGarbage;
    const DWORD RF_Unusable = RF_Dying | RF_ClassDefaultObject | RF_ArchetypeObject;

    typedef void (*ProcessEventFn)(void* Object, void* Function, void* Parms);

    static BYTE* GNames = NULL;
    static BYTE* GUObjectArray = NULL;
    static ProcessEventFn GProcessEvent = NULL;

    template <typename T> T Read(const void* Base, SIZE_T Offset) {
        T Value = T();
        __try { if (Base != NULL) Value = *(const T*)((const BYTE*)Base + Offset); }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
        return Value;
    }

    static const BYTE* FNameEntry(DWORD Index) {
        const BYTE* Block = Read<const BYTE*>(GNames, FNamePool_Blocks + (Index >> 16) * sizeof(void*));
        return Block != NULL ? Block + (Index & 0xFFFF) * 2 : NULL;
    }

    static bool GetPlainNameString(const BYTE* Entry, char* Buffer, int Size) {
        WORD Header = Read<WORD>(Entry, 0);
        int Length = Header >> FNameEntryHeader_LenShift;
        Buffer[0] = 0;
        if (Entry == NULL || (Header & FNameEntryHeader_bIsWide) || Length <= 0 || Length >= Size) return false;
        for (int i = 0; i < Length; i++) Buffer[i] = Read<char>(Entry, 2 + i);
        Buffer[Length] = 0;
        return true;
    }

    static bool FNameEntryEquals(const BYTE* Entry, const char* Text) {
        char Buffer[256];
        if ((size_t)(Read<WORD>(Entry, 0) >> FNameEntryHeader_LenShift) != strlen(Text)) return false;
        return GetPlainNameString(Entry, Buffer, sizeof(Buffer)) && _stricmp(Buffer, Text) == 0;
    }

    static int FNameFind(const char* Text) {
        DWORD CurrentBlock = Read<DWORD>(GNames, FNamePool_CurrentBlock);
        DWORD CurrentCursor = Read<DWORD>(GNames, FNamePool_CurrentByteCursor);
        for (DWORD Block = 0; Block <= CurrentBlock; Block++) {
            const BYTE* Base = Read<const BYTE*>(GNames, FNamePool_Blocks + Block * sizeof(void*));
            DWORD End = Block == CurrentBlock ? CurrentCursor : FNamePool_BlockBytes;
            for (DWORD Offset = 0; Base != NULL && Offset + 2 <= End;) {
                WORD Header = Read<WORD>(Base, Offset);
                DWORD Length = Header >> FNameEntryHeader_LenShift;
                if (Length == 0) break;
                if (FNameEntryEquals(Base + Offset, Text)) return (int)((Block << 16) | (Offset / 2));
                Offset += (2 + Length * ((Header & FNameEntryHeader_bIsWide) ? 2 : 1) + 1) & ~1u;
            }
        }
        return -1;
    }

    static int GetObjectArrayNum() {
        return Read<int>(GUObjectArray, FUObjectArray_NumElements);
    }

    static void* IndexToObject(int Index) {
        if (Index < 0 || Index >= GetObjectArrayNum()) return NULL;
        BYTE* Chunk = Read<BYTE*>(Read<BYTE**>(GUObjectArray, FUObjectArray_Objects), (Index / FUObjectArray_ElementsPerChunk) * sizeof(void*));
        return Read<void*>(Chunk, (Index % FUObjectArray_ElementsPerChunk) * FUObjectItem_Size + FUObjectItem_Object);
    }

    static bool IsA(void* Object, void* Class) {
        for (void* Walk = Read<void*>(Object, UObject_ClassPrivate); Walk != NULL; Walk = Read<void*>(Walk, UStruct_SuperStruct)) {
            if (Walk == Class) return true;
        }
        return false;
    }

    static bool IsStillAlive(void* Object, int UniqueID, void* Class) {
        if (Object == NULL || IndexToObject(UniqueID) != Object) return false;
        return (Read<DWORD>(Object, UObject_ObjectFlags) & RF_Dying) == 0 && IsA(Object, Class);
    }

    static bool GetNameEquals(void* Object, const char* Name) {
        if (Object == NULL || Read<DWORD>(Object, UObject_NameNumber) != 0) return false;
        return FNameEntryEquals(FNameEntry(Read<DWORD>(Object, UObject_NamePrivate)), Name);
    }

    static void* StaticFindObject(const char* ClassName, const char* Name) {
        for (int i = 0, Num = GetObjectArrayNum(); i < Num; i++) {
            void* Object = IndexToObject(i);
            if (GetNameEquals(Object, Name) && GetNameEquals(Read<void*>(Object, UObject_ClassPrivate), ClassName)) return Object;
        }
        return NULL;
    }

    static void* GetProcessEvent() {
        void** VTable = Read<void**>(IndexToObject(0), 0);
        return Read<void*>(VTable, UObject_ProcessEventSlot * sizeof(void*));
    }

    static bool Init() {
        BYTE* Module = (BYTE*)GetModuleHandleA("Wrc-Win64-ShippingDRM.exe");
        if (Module == NULL) return false;
        const BYTE* FirstBlock = Read<const BYTE*>(Module + GNamesRva, FNamePool_Blocks);
        if (Read<DWORD>(FirstBlock, 2) != 0x656E6F4E) return false;
        BYTE* Objects = Module + GUObjectArrayRva;
        void* First = Read<void*>(Read<BYTE*>(Read<BYTE**>(Objects, FUObjectArray_Objects), 0), FUObjectItem_Object);
        if (Read<int>(Objects, FUObjectArray_NumElements) <= 0 || First == NULL || Read<int>(First, UObject_InternalIndex) != 0) return false;
        GNames = Module + GNamesRva;
        GUObjectArray = Objects;
        return true;
    }

}
