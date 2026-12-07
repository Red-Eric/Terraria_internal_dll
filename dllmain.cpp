#include <Windows.h>
#include <cstdio>
#include <iostream>
#include <cstdint>
#include "class/player.hpp"
#include "class/npc.hpp"
#include "scanner.hpp"
#include "patterns.hpp"
#include "globals.hpp"
#include "type.hpp"
#include "menu/menu.hpp"

DWORD WINAPI MenuThread(LPVOID)
{
    Menu::Run();
    return 0;
}


static void UpdateValidTargets()
{
    global::validetarget.clear();

    if (!global::entitylistArray)
        return;

    std::uint32_t arr = *reinterpret_cast<std::uint32_t*>(global::entitylistArray);
    if (!arr)
        return;

    std::uint32_t count = *reinterpret_cast<std::uint32_t*>(arr + NPC::ARRAY_LENGTH);
    if (count == 0 || count > 1000)
        return;

    for (std::uint32_t i = 0; i < count; i++)
    {
        std::uint32_t npcAddr =
            *reinterpret_cast<std::uint32_t*>(arr + NPC::ARRAY_DATA + i * 4);

        if (!npcAddr)
            continue;

        NPC* npc = reinterpret_cast<NPC*>(npcAddr);

        if (npc->get_health() > 0 &&
            !npc->get_dontTakeDamage() &&
            !npc->get_friendly())
        {
            global::validetarget.push_back(npc);
        }
    }
}


DWORD WINAPI injected_thread(LPVOID lpParam)
{
    HMODULE hModule = (HMODULE)lpParam;

    AllocConsole();

    FILE* f = nullptr;
    freopen_s(&f, "CONOUT$", "w", stdout);

    Patterns::Signature sigs;

    std::uint8_t* p = nullptr;
    std::uint8_t* p2 = nullptr;
    std::uint8_t* p3 = nullptr;
    std::uint8_t* p4 = nullptr;
    std::uint8_t* p5 = nullptr;

    while (!p || !p2 || !p3 || !p4)
    {
        if (!p)
            p = Scanner::find(sigs.localPlayer);

        if (!p2)
            p2 = Scanner::find(sigs.updateTimeRate);

        if (!p3)
            p3 = Scanner::find(sigs.entitylist);

        if (!p4)
            p4 = Scanner::find(sigs.CanHitEntity);
        if (!p5)
            p5 = Scanner::find(sigs.PickAmmoPattern);

        Sleep(1000);
    }

    std::uint32_t playerFieldAddr = 0;
    std::uint32_t myPlayerFieldAddr = 0;
    std::uint32_t fastFwdFieldAddr = 0;
    std::uint32_t entityFieldAddr = 0;

    if (p)
    {
        playerFieldAddr = *reinterpret_cast<std::uint32_t*>(p + 1);
        myPlayerFieldAddr = *reinterpret_cast<std::uint32_t*>(p + 7);

        std::uint32_t arr =
            *reinterpret_cast<std::uint32_t*>(playerFieldAddr);

        std::uint32_t idx =
            *reinterpret_cast<std::uint32_t*>(myPlayerFieldAddr);

        if (arr)
        {
            std::uint32_t basePlayer =
                *reinterpret_cast<std::uint32_t*>(arr + idx * 4 + 8);

            global::basePlayer = basePlayer;
        }
    }

    if (p2)
    {
        std::int32_t rel =
            *reinterpret_cast<std::int32_t*>(p2 + 4);

        std::uint8_t* a = p2 + 8 + rel;

        if (a[0] == 0x80 && a[1] == 0x3D)
        {
            fastFwdFieldAddr =
                *reinterpret_cast<std::uint32_t*>(a + 2);

            global::fastTime = fastFwdFieldAddr;
        }
    }

    if (p3)
    {
        entityFieldAddr = *reinterpret_cast<std::uint32_t*>(p3 + 1);
        global::entitylistArray = entityFieldAddr;
        std::uint32_t arr =
            *reinterpret_cast<std::uint32_t*>(entityFieldAddr);

        if (arr)
        {
            std::uint32_t count =
                *reinterpret_cast<std::uint32_t*>(arr + NPC::ARRAY_LENGTH);
            std::cout << "[+] NPC array: 0x" << std::hex << arr
                << " | count: " << std::dec << count << std::endl;
        }
    }

    if (p4)
    {
        global::canHitEntity = reinterpret_cast<CanHitEntity_t>(p4);
        std::cout << "[+] CanHitEntity: 0x" << std::hex
            << reinterpret_cast<std::uintptr_t>(p4) << std::dec << std::endl;
    }
    if (p5) {
        global::removeAmmoaddrss = reinterpret_cast<std::uint32_t>(p5);
    }

    HANDLE hMenuThread = CreateThread(
        nullptr,
        0,
        MenuThread,
        nullptr,
        0,
        nullptr
    );

    std::cout << "[+] DLL is running. Press RIGHT SHIFT to detach." << std::endl;

    while (!(GetAsyncKeyState(VK_RSHIFT) & 0x8000))
    {

        

        Sleep(10);
    }

    std::cout << "[+] Detaching DLL..." << std::endl;

    Menu::Stop();

    if (hMenuThread)
    {
        WaitForSingleObject(hMenuThread, 3000);
        CloseHandle(hMenuThread);
    }

    if (f)
        fclose(f);

    FreeConsole();
    FreeLibraryAndExitThread(hModule, 0);

    return 0;
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved)
{
    if (fdwReason == DLL_PROCESS_ATTACH)
    {
        DisableThreadLibraryCalls(hinstDLL);

        HANDLE h = CreateThread(
            NULL,
            0,
            injected_thread,
            hinstDLL,
            0,
            NULL
        );

        if (h)
            CloseHandle(h);
    }

    return TRUE;
}