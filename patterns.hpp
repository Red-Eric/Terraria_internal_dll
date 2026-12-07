
#pragma once

namespace Patterns {

    struct Signature {
        const char* localPlayer =
            "A1 ?? ?? ?? ?? "
            "8B 15 ?? ?? ?? ?? "
            "3B 50 04 "
            "73 05 "
            "8B 44 90 08 "
            "C3 "
            "E8 ?? ?? ?? ?? "
            "CC";

        const char* PickAmmoPattern =
            "FF 48 64 "
            "8B 45 DC "
            "83 78 64 00 "
            "7F 0A "
            "8B 4D DC "
            "33 D2 "
            "E8 ?? ?? ?? ?? "
            "8D 65 F4 "
            "5B 5E 5F 5D "
            "C2 1C 00";

        const char* entitylist =
            "A1 ?? ?? ?? ?? " 
            "8B 93 CC 00 00 00 "
            "3B 50 04 "
            "0F 83 ?? ?? ?? ?? "
            "8B 44 90 08 "
            "8B 80 1C 01 00 00 "
            "89 83 1C 01 00 00";

        const char* CanHitEntity =
            "55 "
            "8B EC "
            "57 "
            "56 "
            "53 "
            "83 EC 1C "
            "3A 41 20 "
            "8D 71 20 "
            "D9 06 "
            "D9 46 04 "
            "8B 59 10 "
            "8B 79 14 "
            "3A 42 20 "
            "8D 72 20 "
            "D9 06 "
            "D9 5D DC "
            "D9 46 04 "
            "D9 5D D8 "
            "8B 72 10 "
            "8B 42 14 "
            "89 45 E8 "
            "83 EC 04 "
            "D9 1C 24 "
            "83 EC 04 "
            "D9 1C 24 "
            "8D 4D EC "
            "FF 15 ?? ?? ?? ?? "
            "FF 75 D8 "
            "FF 75 DC "
            "8D 4D E0 "
            "FF 15 ?? ?? ?? ?? "
            "8D 45 EC "
            "83 EC 08 "
            "F3 0F 7E 00 "
            "66 0F D6 04 24 "
            "8D 45 E0 "
            "83 EC 08 "
            "F3 0F 7E 00 "
            "66 0F D6 04 24 "
            "56 "
            "FF 75 E8 "
            "8B CB "
            "8B D7 "
            "FF 15 ?? ?? ?? ?? "
            "8D 65 F4 "
            "5B "
            "5E "
            "5F "
            "5D "
            "C3";


        const char* isFastForwardingTime =
            "80 3D ?? ?? ?? ?? 00 "
            "75 08 "
            "0F B6 05 ?? ?? ?? ?? "
            "C3 "
            "B8 01 00 00 00 "
            "C3";

        const char* updateTimeRate =
            "83 EC 08 "
            "E8 ?? ?? ?? ?? "
            "85 C0 "
            "74 1A "
            "C7 05 ?? ?? ?? ?? 3C 00 00 00 "
            "C7 05 ?? ?? ?? ?? 01 00 00 00 "
            "8D 65 FC "
            "5E "
            "5D "
            "C3 "
            "8B 15 ?? ?? ?? ?? "
            "38 02 "
            "A1 ?? ?? ?? ?? "
            "0F B6 48 12 "
            "38 02 "
            "A1 ?? ?? ?? ?? "
            "8B 50 30 "
            "A1 ?? ?? ?? ?? "
            "3B 05 ?? ?? ?? ?? "
            "75 0A "
            "85 C0 "
            "0F 9F C0 "
            "0F B6 C0 "
            "EB 02 "
            "33 C0 "
            "25 FF 00 00 00 "
            "89 45 F8";
    };

}
