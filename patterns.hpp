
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

        const char* entitylist =
            "A1 ?? ?? ?? ?? " 
            "8B 93 CC 00 00 00 "
            "3B 50 04 "
            "0F 83 ?? ?? ?? ?? "
            "8B 44 90 08 "
            "8B 80 1C 01 00 00 "
            "89 83 1C 01 00 00";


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
