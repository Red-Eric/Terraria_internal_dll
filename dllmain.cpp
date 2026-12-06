#include <Windows.h>
#include<iostream>
#include <vector>
#include "scanner.hpp"
#include "patterns.hpp"
#include "globals.hpp"


DWORD WINAPI injected_thread(LPVOID lpParam) {
    HMODULE hModule = (HMODULE)lpParam;
    AllocConsole();



    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);

    Patterns::Signature sigs;

    std::uint8_t* p = nullptr;
    std::uint8_t* p2 = nullptr; 

    while (!(GetAsyncKeyState(VK_RSHIFT) & 0x8000)) {
        if (!p)  p = Scanner::find(sigs.localPlayer);
        if (!p2) p2 = Scanner::find(sigs.updateTimeRate);

        if (p && p2) {
            break;
        }
        Sleep(500);
    }

    std::uint32_t playerFieldAddr = 0, myPlayerFieldAddr = 0;
    std::uint32_t fastFwdFieldAddr = 0;

    if (p) {
        playerFieldAddr = *reinterpret_cast<std::uint32_t*>(p + 1);
        myPlayerFieldAddr = *reinterpret_cast<std::uint32_t*>(p + 7);

        std::uint32_t arr = *reinterpret_cast<std::uint32_t*>(playerFieldAddr);    // eax
        std::uint32_t idx = *reinterpret_cast<std::uint32_t*>(myPlayerFieldAddr);  // edx

        if (arr) {
            std::uint32_t basePlayer = *reinterpret_cast<std::uint32_t*>(arr + idx * 4 + 8);
            global::basePlayer = basePlayer;
        }
    }

    // ---- updateTimeRate -> suivre le call ----
    if (p2) {

        std::int32_t  rel = *reinterpret_cast<std::int32_t*>(p2 + 4);
        std::uint8_t* a = p2 + 8 + rel;                  

        if (a[0] == 0x80 && a[1] == 0x3D) {
            fastFwdFieldAddr = *reinterpret_cast<std::uint32_t*>(a + 2);
            BYTE value = *reinterpret_cast<BYTE*>(fastFwdFieldAddr);

            global::fastTime = fastFwdFieldAddr;
        }
    }

    

    std::cout << "dettach" << std::endl;

    FreeConsole();
    FreeLibraryAndExitThread(hModule, 0);
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    if (fdwReason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinstDLL);
        CreateThread(NULL, 0, injected_thread, hinstDLL, 0, NULL);
    }
    return TRUE;
}