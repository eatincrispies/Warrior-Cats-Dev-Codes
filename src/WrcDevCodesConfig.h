#pragma once
#include <windows.h>
#include <stdlib.h>
#include <string.h>

namespace WrcDevCodesConfig {

    const int MaxExtraKonamiCodes = 16;

    struct FExtraKonamiCode {
        char GameplayTag[96];
        char KeySequence[160];
    };

    static bool bPadCodes, bKeyCheats, bBeep;
    static float KonamiCodeTimeThreshold;
    static FExtraKonamiCode ExtraKonamiCodes[MaxExtraKonamiCodes];
    static int NumExtraKonamiCodes;

    static bool ReadBool(const char* Path, const char* Key, const char* Default) {
        char Text[32];
        GetPrivateProfileStringA("Settings", Key, Default, Text, sizeof(Text), Path);
        return _strnicmp(Text, "True", 4) == 0 || strcmp(Text, "1") == 0;
    }

    static void Load(HMODULE Module) {
        char Path[MAX_PATH + 32], Text[32], Keys[4096];
        GetModuleFileNameA(Module, Path, MAX_PATH);
        char* Slash = strrchr(Path, '\\');
        strcpy(Slash != NULL ? Slash + 1 : Path, "DevConfiguration.ini");
        bPadCodes = ReadBool(Path, "PadCodes", "True");
        bKeyCheats = ReadBool(Path, "KeyCheats", "False");
        bBeep = ReadBool(Path, "Beep", "True");
        GetPrivateProfileStringA("Settings", "PressWindow", "0.5", Text, sizeof(Text), Path);
        KonamiCodeTimeThreshold = (float)atof(Text);
        GetPrivateProfileStringA("ExtraCodes", NULL, "", Keys, sizeof(Keys), Path);
        for (const char* Key = Keys; *Key != 0 && NumExtraKonamiCodes < MaxExtraKonamiCodes; Key += strlen(Key) + 1) {
            FExtraKonamiCode* Code = &ExtraKonamiCodes[NumExtraKonamiCodes];
            strncpy(Code->GameplayTag, Key, sizeof(Code->GameplayTag) - 1);
            GetPrivateProfileStringA("ExtraCodes", Key, "", Code->KeySequence, sizeof(Code->KeySequence), Path);
            if (Code->KeySequence[0] != 0) NumExtraKonamiCodes++;
        }
    }

}
