#ifndef NOMINMAX
#define NOMINMAX
#endif

#include "menu.hpp"

#include <Windows.h>
#include <GL/gl.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <iostream>
#include <iterator>
#include <thread>

#define GLFW_EXPOSE_NATIVE_WIN32

#include "../dependencies/glfw/include/glfw3.h"
#include "../dependencies/glfw/include/glfw3native.h"

#include "../dependencies/imgui/imgui.h"
#include "../dependencies/imgui/backends/imgui_impl_glfw.h"
#include "../dependencies/imgui/backends/imgui_impl_opengl3.h"

#include "../class/player.hpp"
#include "../class/item.hpp"
#include "../globals.hpp"

#pragma comment(lib, "opengl32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "shell32.lib")

#pragma comment(lib, "dependencies/glfw/lib/glfw3.lib")

namespace
{
    GLFWwindow* g_window = nullptr;
    HWND g_hwnd = nullptr;
    HWND g_prevForeground = nullptr;

    std::atomic<bool> g_running = false;
    std::atomic<bool> g_stopRequested = false;

    bool g_menuVisible = false;
    int g_clickThrough = -1;

    bool   g_menuRectValid = false;
    ImVec2 g_menuPos = ImVec2(0.0f, 0.0f);
    ImVec2 g_menuSize = ImVec2(0.0f, 0.0f);

    constexpr float kMenuHoverPadding = 8.0f;
    constexpr bool kStartVisible = true;

    bool SafeRead(std::uintptr_t addr, void* out, std::size_t size)
    {
        __try
        {
            std::memcpy(out, reinterpret_cast<const void*>(addr), size);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    bool SafeWrite(std::uintptr_t addr, const void* in, std::size_t size)
    {
        __try
        {
            std::memcpy(reinterpret_cast<void*>(addr), in, size);
            return true;
        }
        __except (EXCEPTION_EXECUTE_HANDLER)
        {
            return false;
        }
    }

    std::atomic<std::uintptr_t> g_player = 0;
    std::atomic<bool> g_playerOk = false;

    bool ReadInt(std::uintptr_t offset, int& out)
    {
        const std::uintptr_t p = g_player;
        return p && SafeRead(p + offset, &out, sizeof(int));
    }

    bool WriteInt(std::uintptr_t offset, int value)
    {
        const std::uintptr_t p = g_player;
        return p && SafeWrite(p + offset, &value, sizeof(int));
    }

    bool WriteBool(std::uintptr_t offset, bool value)
    {
        const std::uintptr_t p = g_player;
        const std::uint8_t v = value ? 1 : 0;
        return p && SafeWrite(p + offset, &v, sizeof(v));
    }

    bool ReadPosition(Vector2& out)
    {
        const std::uintptr_t p = g_player;
        return p && SafeRead(p + Player::POS_X, &out, sizeof(Vector2));
    }

    bool WritePosition(const Vector2& value)
    {
        const std::uintptr_t p = g_player;
        return p && SafeWrite(p + Player::POS_X, &value, sizeof(Vector2));
    }

    void RefreshPlayer()
    {
        const std::uintptr_t p = static_cast<std::uintptr_t>(global::basePlayer);

        g_player = p;
        g_playerOk = false;

        if (!p)
            return;

        int hpMax = 0;

        if (SafeRead(p + Player::STAT_LIFE_MAX2, &hpMax, sizeof(hpMax)) &&
            hpMax >= 1 && hpMax <= 100000)
        {
            g_playerOk = true;
        }
    }

    constexpr int kMaxBuffSlots = 64;
    constexpr int kInfiniteTicks = 0x3FFFFFFF;
    constexpr int kBuffMinMinutes = 1;
    constexpr int kBuffMaxMinutes = 1440;

    int g_buffMinutes = 15;

    struct BuffArrays
    {
        std::uintptr_t typeData;
        std::uintptr_t timeData;
        int len;
    };

    bool GetBuffArrays(BuffArrays& out)
    {
        out.typeData = 0;
        out.timeData = 0;
        out.len = 0;

        const std::uintptr_t p = g_player;

        if (!p)
            return false;

        std::uintptr_t typeArr = 0;
        std::uintptr_t timeArr = 0;

        if (!SafeRead(p + Player::BUFF_TYPE, &typeArr, sizeof(typeArr)) ||
            !SafeRead(p + Player::BUFF_TIME, &timeArr, sizeof(timeArr)))
            return false;

        if (!typeArr || !timeArr)
            return false;

        int lenType = 0;
        int lenTime = 0;

        if (!SafeRead(typeArr + Player::ARRAY_LENGTH, &lenType, sizeof(int)) ||
            !SafeRead(timeArr + Player::ARRAY_LENGTH, &lenTime, sizeof(int)))
            return false;

        if (lenType < 1 || lenType > kMaxBuffSlots || lenTime != lenType)
            return false;

        out.typeData = typeArr + Player::ARRAY_DATA;
        out.timeData = timeArr + Player::ARRAY_DATA;
        out.len = lenType;

        return true;
    }

    bool ReadBuffArrays(const BuffArrays& a, int* types, int* times)
    {
        const std::size_t bytes = static_cast<std::size_t>(a.len) * sizeof(int);

        return SafeRead(a.typeData, types, bytes) &&
            SafeRead(a.timeData, times, bytes);
    }

    int FindBuffSlot(const BuffArrays& a, const int* types, int id)
    {
        for (int i = 0; i < a.len; ++i)
        {
            if (types[i] == id)
                return i;
        }

        return -1;
    }

    bool AddBuff(int id, int ticks)
    {
        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

        if (!GetBuffArrays(a) || !ReadBuffArrays(a, types, times))
            return false;

        int slot = FindBuffSlot(a, types, id);

        if (slot < 0)
            slot = FindBuffSlot(a, types, 0);

        if (slot < 0)
            return false;

        const std::uintptr_t off = static_cast<std::uintptr_t>(slot) * sizeof(int);

        return SafeWrite(a.timeData + off, &ticks, sizeof(int)) &&
            SafeWrite(a.typeData + off, &id, sizeof(int));
    }

    bool DelBuff(int id)
    {
        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

        if (!GetBuffArrays(a) || !ReadBuffArrays(a, types, times))
            return false;

        const int slot = FindBuffSlot(a, types, id);

        if (slot < 0)
            return true;

        for (int i = slot; i < a.len - 1; ++i)
        {
            types[i] = types[i + 1];
            times[i] = times[i + 1];
        }

        types[a.len - 1] = 0;
        times[a.len - 1] = 0;

        const std::size_t bytes = static_cast<std::size_t>(a.len) * sizeof(int);

        return SafeWrite(a.timeData, times, bytes) &&
            SafeWrite(a.typeData, types, bytes);
    }

    bool DelAllBuffs()
    {
        BuffArrays a{};

        if (!GetBuffArrays(a))
            return false;

        int zeros[kMaxBuffSlots] = {};

        const std::size_t bytes = static_cast<std::size_t>(a.len) * sizeof(int);

        return SafeWrite(a.timeData, zeros, bytes) &&
            SafeWrite(a.typeData, zeros, bytes);
    }

    enum BuffCategory
    {
        CAT_POTIONS = 0,
        CAT_FOOD,
        CAT_ENV,
        CAT_PETS,
        CAT_LIGHT,
        CAT_MOUNTS,
        CAT_COUNT
    };

    const char* const g_categoryNames[CAT_COUNT] =
    {
        "Potions",
        "Nourriture et flacons",
        "Environnementaux",
        "Familiers",
        "Familiers de lumiere",
        "Montures",
    };

    struct BuffEntry
    {
        int id;
        const char* name;
        const char* desc;
        int category;
    };

    const BuffEntry g_buffList[] =
    {
        {   1, "ObsidianSkin", "Immunite aux degats de lave.", CAT_POTIONS },
        {   2, "Regeneration", "Augmente la regeneration de sante.", CAT_POTIONS },
        {   3, "Swiftness", "Augmente la vitesse de deplacement de 25 %.", CAT_POTIONS },
        {   4, "Gills", "Permet de respirer sous l'eau.", CAT_POTIONS },
        {   5, "Ironskin", "Augmente la defense de 8 points.", CAT_POTIONS },
        {   6, "ManaRegeneration", "Augmente la regeneration de mana.", CAT_POTIONS },
        {   7, "MagicPower", "Augmente les degats magiques de 20 %.", CAT_POTIONS },
        {   8, "Featherfall", "Ralentit la vitesse de chute.", CAT_POTIONS },
        {   9, "Spelunker", "Met en evidence les minerais et les tresors.", CAT_POTIONS },
        {  10, "Invisibility", "Rend le joueur invisible.", CAT_POTIONS },
        {  11, "Shine", "Emet de la lumiere autour du joueur.", CAT_POTIONS },
        {  12, "NightOwl", "Ameliore la vision nocturne.", CAT_POTIONS },
        {  13, "Battle", "Augmente le taux d'apparition des ennemis.", CAT_POTIONS },
        {  14, "Thorns", "Renvoie des degats aux attaquants.", CAT_POTIONS },
        {  15, "WaterWalking", "Permet de marcher sur les liquides.", CAT_POTIONS },
        {  16, "Archery", "Augmente les degats et la vitesse des fleches.", CAT_POTIONS },
        {  17, "Hunter", "Met en evidence les ennemis.", CAT_POTIONS },
        {  18, "Gravitation", "Permet d'inverser la gravite.", CAT_POTIONS },
        { 104, "Mining", "Augmente la vitesse de minage de 25 %.", CAT_POTIONS },
        { 105, "Heartreach", "Augmente la portee d'attraction des coeurs.", CAT_POTIONS },
        { 106, "Calm", "Reduit le taux d'apparition des ennemis.", CAT_POTIONS },
        { 107, "Builder", "Augmente la portee de placement et la vitesse de construction.", CAT_POTIONS },
        { 108, "Titan", "Augmente le recul des armes.", CAT_POTIONS },
        { 109, "Flipper", "Permet de nager plus facilement.", CAT_POTIONS },
        { 110, "Summoning", "Augmente le nombre maximum de sbires de 1.", CAT_POTIONS },
        { 111, "Dangersense", "Met en evidence les pieges et les dangers.", CAT_POTIONS },
        { 112, "AmmoReservation", "Donne 20 % de chances de ne pas consommer de munitions.", CAT_POTIONS },
        { 113, "Lifeforce", "Augmente la sante maximale de 20 %.", CAT_POTIONS },
        { 114, "Endurance", "Reduit les degats subis de 10 %.", CAT_POTIONS },
        { 115, "Rage", "Augmente les chances de coup critique de 10 %.", CAT_POTIONS },
        { 116, "Inferno", "Cree un anneau de feu autour du joueur.", CAT_POTIONS },
        { 117, "Wrath", "Augmente les degats infliges de 10 %.", CAT_POTIONS },
        { 121, "Fishing", "Augmente la puissance de peche.", CAT_POTIONS },
        { 122, "Sonar", "Revele ce qui mord a l'hamecon.", CAT_POTIONS },
        { 123, "Crate", "Augmente les chances d'obtenir des caisses en pechant.", CAT_POTIONS },
        { 124, "Warmth", "Reduit les degats provenant des sources froides.", CAT_POTIONS },

        {  26, "WellFed", "Ameliore les statistiques generales du joueur.", CAT_FOOD },
        {  71, "WeaponImbueVenom", "Les attaques de melee empoisonnent les ennemis.", CAT_FOOD },
        {  73, "WeaponImbueCursedFlames", "Les attaques de melee infligent des flammes maudites.", CAT_FOOD },
        {  74, "WeaponImbueFire", "Les attaques de melee enflamment les ennemis.", CAT_FOOD },
        {  75, "WeaponImbueGold", "Les attaques de melee appliquent l'effet Midas.", CAT_FOOD },
        {  76, "WeaponImbueIchor", "Les attaques de melee appliquent Ichor.", CAT_FOOD },
        {  77, "WeaponImbueNanites", "Les attaques de melee appliquent Nanites.", CAT_FOOD },
        {  78, "WeaponImbueConfetti", "Les attaques de melee produisent des confettis.", CAT_FOOD },
        {  79, "WeaponImbuePoison", "Les attaques de melee empoisonnent les ennemis.", CAT_FOOD },

        {  29, "Clairvoyance", "Ameliore les statistiques magiques.", CAT_ENV },
        {  48, "Honey", "Augmente la regeneration de sante dans le miel.", CAT_ENV },
        {  87, "Campfire", "Augmente la regeneration de sante pres d'un feu.", CAT_ENV },
        {  89, "HeartLamp", "Augmente la regeneration de sante a proximite.", CAT_ENV },
        {  93, "AmmoBox", "Reduit les chances de consommer des munitions.", CAT_ENV },
        { 146, "Sunflower", "Augmente la vitesse et reduit l'apparition des ennemis.", CAT_ENV },
        { 147, "MonsterBanner", "Augmente les degats contre le type d'ennemi de la banniere.", CAT_ENV },
        { 150, "Bewitched", "Augmente le nombre maximum de sbires de 1.", CAT_ENV },
        { 157, "PeaceCandle", "Reduit le taux d'apparition des ennemis.", CAT_ENV },
        { 158, "StarInBottle", "Augmente la regeneration de mana.", CAT_ENV },
        { 159, "Sharpened", "Augmente la penetration d'armure des armes de melee.", CAT_ENV },
        { 165, "DryadsWard", "Augmente la defense et la regeneration de sante.", CAT_ENV },

        {  40, "PetBunny", "Invoque un lapin familier.", CAT_PETS },
        {  41, "BabyPenguin", "Invoque un petit manchot familier.", CAT_PETS },
        {  42, "PetTurtle", "Invoque une tortue familiere.", CAT_PETS },
        {  45, "BabyEater", "Invoque un petit devoreur familier.", CAT_PETS },
        {  50, "BabySkeletronHead", "Invoque une tete de Squeletron familiere.", CAT_PETS },
        {  51, "BabyHornet", "Invoque un petit frelon familier.", CAT_PETS },
        {  52, "TikiSpirit", "Invoque un esprit Tiki familier.", CAT_PETS },
        {  53, "PetLizard", "Invoque un lezard familier.", CAT_PETS },
        {  54, "PetParrot", "Invoque un perroquet familier.", CAT_PETS },
        {  55, "BabyTruffle", "Invoque un petit champignon familier.", CAT_PETS },
        {  56, "PetSapling", "Invoque un arbuste familier.", CAT_PETS },
        {  61, "BabyDinosaur", "Invoque un dinosaure familier.", CAT_PETS },
        {  64, "BabySlime", "Invoque une petite gelee familiere.", CAT_PETS },
        {  65, "EyeballSpring", "Invoque un globe oculaire familier.", CAT_PETS },
        {  66, "BabySnowman", "Invoque un petit homme de neige familier.", CAT_PETS },
        {  81, "PetSpider", "Invoque une araignee familiere.", CAT_PETS },
        {  82, "Squashling", "Invoque un familier en forme de citrouille.", CAT_PETS },
        {  84, "BlackCat", "Invoque un chat noir familier.", CAT_PETS },
        {  85, "CursedSapling", "Invoque un arbuste maudit familier.", CAT_PETS },
        {  91, "Puppy", "Invoque un chiot familier.", CAT_PETS },
        {  92, "BabyGrinch", "Invoque un petit grinch familier.", CAT_PETS },
        { 127, "ZephyrFish", "Invoque un poisson familier.", CAT_PETS },
        { 136, "MiniMinotaur", "Invoque un mini Minotaure familier.", CAT_PETS },
        { 154, "BabyFaceMonster", "Invoque un familier monstre.", CAT_PETS },
        { 191, "CompanionCube", "Invoque un cube compagnon.", CAT_PETS },
        { 200, "PetDD2Gato", "Invoque un Gato a helice familier.", CAT_PETS },

        {  19, "ShadowOrb", "Accorde une lumiere provenant d'un orbe.", CAT_LIGHT },
        {  27, "FairyBlue", "Invoque une fee bleue qui accompagne le joueur.", CAT_LIGHT },
        {  57, "Wisp", "Invoque une lumiere qui accompagne le joueur.", CAT_LIGHT },
        { 101, "FairyRed", "Invoque une fee rouge familiere.", CAT_LIGHT },
        { 102, "FairyGreen", "Invoque une fee verte familiere.", CAT_LIGHT },
        { 152, "MagicLantern", "Fournit une lumiere qui suit le joueur.", CAT_LIGHT },
        { 155, "CrimsonHeart", "Fournit une lumiere provenant d'un coeur carmin.", CAT_LIGHT },
        { 190, "SuspiciousTentacle", "Invoque une tentacule lumineuse.", CAT_LIGHT },

        {  90, "Rudolph", "Invoque un renne comme monture.", CAT_MOUNTS },
        { 128, "BunnyMount", "Invoque une monture lapin.", CAT_MOUNTS },
        { 129, "PigronMount", "Invoque une monture Pigron.", CAT_MOUNTS },
        { 130, "SlimeMount", "Invoque une monture gelee.", CAT_MOUNTS },
        { 131, "TurtleMount", "Invoque une monture tortue.", CAT_MOUNTS },
        { 132, "BeeMount", "Invoque une monture abeille.", CAT_MOUNTS },
        { 141, "UFOMount", "Invoque une monture OVNI volante.", CAT_MOUNTS },
        { 142, "DrillMount", "Invoque une monture foreuse.", CAT_MOUNTS },
        { 143, "ScutlixMount", "Invoque une monture Scutlix.", CAT_MOUNTS },
        { 162, "UnicornMount", "Invoque une monture licorne.", CAT_MOUNTS },
        { 168, "CuteFishronMount", "Invoque une monture Dracosson.", CAT_MOUNTS },
        { 193, "BasiliskMount", "Invoque une monture basilic.", CAT_MOUNTS },
    };

    struct BoolFeature
    {
        const char* name;
        std::uintptr_t offset;
        bool enabled;
        bool wasEnabled;
    };

    struct IntFeature
    {
        const char* name;
        std::uintptr_t offset;
        int value;
        int minV;
        int maxV;
        std::uintptr_t dynMaxOffset;
    };

#define BF(label, off) { label, off, false, false }
#define INTF(label, off, val, mn, mx, dyn) { label, off, val, mn, mx, dyn }

    IntFeature g_stats[] =
    {
        INTF("Vie actuelle",            Player::STAT_LIFE,        500, 1, 600, Player::STAT_LIFE_MAX2),
        INTF("Vie max (base)",          Player::STAT_LIFE_MAX,    500, 1, 500, 0),
        INTF("Vie max (finale)",        Player::STAT_LIFE_MAX2,   500, 1, 600, 0),
        INTF("Mana actuel",             Player::STAT_MANA,        200, 0, 400, Player::STAT_MANA_MAX2),
        INTF("Mana max (base)",         Player::STAT_MANA_MAX,    200, 0, 200, 0),
        INTF("Mana max (final)",        Player::STAT_MANA_MAX2,   200, 0, 400, 0),
    };

    BoolFeature g_misc[] =
    {
        BF("Mode fantome (ghost)", Player::GHOST),
    };

#undef BF
#undef INTF

    bool g_fastTime = false;
    bool g_fastTimeWas = false;

    // 1 unite de Main.time = 1 seconde en jeu
    constexpr int kSecondsPerDay = 24 * 60 * 60;
    constexpr int kDawnSeconds = 4 * 3600 + 30 * 60;    // 4:30 AM
    constexpr int kDuskSeconds = 19 * 3600 + 30 * 60;   // 7:30 PM

    int g_clockHour = 12;
    int g_clockMinute = 0;
    int g_clockPm = 1; // 0 = AM, 1 = PM

    bool ReadWorldTime(double& time, bool& isDay)
    {
        const std::uintptr_t timeAddr = static_cast<std::uintptr_t>(global::timeAddrss);
        const std::uintptr_t dayAddr = static_cast<std::uintptr_t>(global::dayTimeAddrss);

        if (!timeAddr || !dayAddr)
            return false;

        std::uint8_t day = 0;

        if (!SafeRead(timeAddr, &time, sizeof(time)) ||
            !SafeRead(dayAddr, &day, sizeof(day)))
            return false;

        // valeurs incoherentes = mauvaise adresse, on n'ecrira pas dedans
        if (day > 1 || !(time >= 0.0 && time <= static_cast<double>(kSecondsPerDay)))
            return false;

        isDay = day != 0;

        return true;
    }

    bool SetWorldTime(double time, bool isDay)
    {
        double oldTime = 0.0;
        bool oldDay = false;

        if (!ReadWorldTime(oldTime, oldDay))
            return false;

        const std::uintptr_t timeAddr = static_cast<std::uintptr_t>(global::timeAddrss);
        const std::uintptr_t dayAddr = static_cast<std::uintptr_t>(global::dayTimeAddrss);

        const double zero = 0.0;
        const std::uint8_t day = isDay ? 1 : 0;

        // time = 0 d'abord : valide de jour comme de nuit pendant le changement
        return SafeWrite(timeAddr, &zero, sizeof(zero)) &&
            SafeWrite(dayAddr, &day, sizeof(day)) &&
            SafeWrite(timeAddr, &time, sizeof(time));
    }

    bool SetWorldClock(int hour12, int minute, bool pm)
    {
        const int hour24 = (hour12 % 12) + (pm ? 12 : 0);
        const int seconds = hour24 * 3600 + minute * 60;

        if (seconds >= kDawnSeconds && seconds < kDuskSeconds)
            return SetWorldTime(static_cast<double>(seconds - kDawnSeconds), true);

        const int night = (seconds - kDuskSeconds + kSecondsPerDay) % kSecondsPerDay;

        return SetWorldTime(static_cast<double>(night), false);
    }

    bool g_infiniteAmmo = false;
    bool g_infiniteAmmoWas = false;

    constexpr int kTeleportSlots = 10;
    constexpr int kTeleportLabelSize = 32;

    struct TeleportSlot
    {
        char label[kTeleportLabelSize];
        Vector2 pos;
    };

    TeleportSlot g_teleport[kTeleportSlots] = {};
    bool g_teleportInit = false;

    void ApplyBoolList(BoolFeature* list, std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            BoolFeature& f = list[i];

            if (f.enabled)
            {
                WriteBool(f.offset, true);
                f.wasEnabled = true;
            }
            else if (f.wasEnabled)
            {
                WriteBool(f.offset, false);
                f.wasEnabled = false;
            }
        }
    }

    void ApplyAmmo()
    {
        if (!global::removeAmmoaddrss)
            return;

        const std::uintptr_t addr = static_cast<std::uintptr_t>(global::removeAmmoaddrss);

        if (g_infiniteAmmo && !g_infiniteAmmoWas)
        {
            const std::uint8_t nops[3] = { 0x90, 0x90, 0x90 };

            if (SafeWrite(addr, nops, sizeof(nops)))
                g_infiniteAmmoWas = true;
        }
        else if (!g_infiniteAmmo && g_infiniteAmmoWas)
        {
            const std::uint8_t original[3] = { 0xFF, 0x48, 0x64 };

            if (SafeWrite(addr, original, sizeof(original)))
                g_infiniteAmmoWas = false;
        }
    }

    void ApplyAll()
    {
        RefreshPlayer();

        ApplyAmmo();

        if (!g_playerOk)
            return;

        ApplyBoolList(g_misc, std::size(g_misc));

        if (global::fastTime)
        {
            const std::uintptr_t addr = static_cast<std::uintptr_t>(global::fastTime);

            if (g_fastTime)
            {
                const std::uint8_t one = 1;
                SafeWrite(addr, &one, 1);
                g_fastTimeWas = true;
            }
            else if (g_fastTimeWas)
            {
                const std::uint8_t zero = 0;
                SafeWrite(addr, &zero, 1);
                g_fastTimeWas = false;
            }
        }
    }

    void WorkerLoop()
    {
        while (!g_stopRequested)
        {
            ApplyAll();
            Sleep(1);
        }
    }

    void SetClickThrough(bool enabled)
    {
        if (!g_hwnd)
            return;

        if (g_clickThrough == (enabled ? 1 : 0))
            return;

        g_clickThrough = enabled ? 1 : 0;

        LONG_PTR exStyle = GetWindowLongPtr(g_hwnd, GWL_EXSTYLE);

        exStyle |= WS_EX_LAYERED;

        if (enabled)
            exStyle |= WS_EX_TRANSPARENT;
        else
            exStyle &= ~WS_EX_TRANSPARENT;

        SetWindowLongPtr(g_hwnd, GWL_EXSTYLE, exStyle);

        SetLayeredWindowAttributes(g_hwnd, 0, 255, LWA_ALPHA);

        SetWindowPos(
            g_hwnd,
            HWND_TOPMOST,
            0, 0, 0, 0,
            SWP_NOMOVE |
            SWP_NOSIZE |
            SWP_NOACTIVATE |
            SWP_FRAMECHANGED
        );
    }

    void UpdateClickThrough()
    {
        if (!g_hwnd)
            return;

        if (!g_menuVisible)
        {
            SetClickThrough(true);
            return;
        }

        POINT pt{};
        GetCursorPos(&pt);
        ScreenToClient(g_hwnd, &pt);

        bool overMenu = false;

        if (g_menuRectValid)
        {
            overMenu =
                pt.x >= g_menuPos.x - kMenuHoverPadding &&
                pt.x <= g_menuPos.x + g_menuSize.x + kMenuHoverPadding &&
                pt.y >= g_menuPos.y - kMenuHoverPadding &&
                pt.y <= g_menuPos.y + g_menuSize.y + kMenuHoverPadding;
        }

        const ImGuiIO& io = ImGui::GetIO();

        const bool dragging =
            io.WantCaptureMouse &&
            (io.MouseDown[0] || io.MouseDown[1]);

        SetClickThrough(!(overMenu || dragging));
    }

    void SetMenuVisible(bool visible)
    {
        if (visible && !g_menuVisible)
        {
            HWND fg = GetForegroundWindow();
            g_prevForeground = (fg != g_hwnd) ? fg : nullptr;
        }

        g_menuVisible = visible;

        if (!g_window)
            return;

        glfwSetInputMode(g_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

        if (visible)
        {
            glfwFocusWindow(g_window);
        }
        else
        {
            g_menuRectValid = false;

            SetClickThrough(true);

            if (g_prevForeground && IsWindow(g_prevForeground))
            {
                SetForegroundWindow(g_prevForeground);
                g_prevForeground = nullptr;
            }
        }
    }

    void HandleInsertKey()
    {
        static bool previousState = false;

        bool currentState =
            (GetAsyncKeyState(VK_INSERT) & 0x8000) != 0;

        if (currentState && !previousState)
        {
            SetMenuVisible(!g_menuVisible);
        }

        previousState = currentState;
    }

    template <std::size_t N>
    void DrawIntList(const char* id, IntFeature(&list)[N])
    {
        ImGui::TextDisabled("Ctrl + clic sur un slider : saisir la valeur exacte");

        const ImGuiTableFlags flags =
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerV;

        if (!ImGui::BeginTable(id, 2, flags, ImVec2(0.0f, 0.0f)))
            return;

        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Option", ImGuiTableColumnFlags_WidthFixed, 180.0f);
        ImGui::TableSetupColumn("Valeur", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableHeadersRow();

        for (IntFeature& f : list)
        {
            ImGui::PushID(&f);

            int hi = f.maxV;

            if (f.dynMaxOffset)
            {
                int live = 0;

                if (ReadInt(f.dynMaxOffset, live) && live > f.minV)
                    hi = live;
            }

            if (hi <= f.minV)
                hi = f.minV + 1;

            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::TextUnformatted(f.name);

            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-FLT_MIN);

            const bool editing = ImGui::IsMouseDown(0) || ImGui::IsMouseDown(1);

            if (!editing)
            {
                int current = 0;

                if (ReadInt(f.offset, current))
                    f.value = std::clamp(current, f.minV, hi);
            }

            if (ImGui::SliderInt("##value", &f.value, f.minV, hi, "%d", ImGuiSliderFlags_AlwaysClamp))
            {
                f.value = std::clamp(f.value, f.minV, hi);
                WriteInt(f.offset, f.value);
            }

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    void DrawPlayerStatus()
    {
        if (g_playerOk)
        {
            ImGui::TextColored(
                ImVec4(0.3f, 1.0f, 0.3f, 1.0f),
                "Player: 0x%08X (OK)",
                static_cast<unsigned>(g_player.load())
            );

            int life = 0, lifeMax = 0, mana = 0, manaMax = 0;

            ReadInt(Player::STAT_LIFE, life);
            ReadInt(Player::STAT_LIFE_MAX2, lifeMax);
            ReadInt(Player::STAT_MANA, mana);
            ReadInt(Player::STAT_MANA_MAX2, manaMax);

            ImGui::Text("Vie : %d / %d    Mana : %d / %d", life, lifeMax, mana, manaMax);
        }
        else
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
                "Player introuvable / invalide (entre dans un monde)"
            );
        }
    }

    void DrawBuffsTab()
    {
        static ImGuiTextFilter filter;

        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

        ImGui::SetNextItemWidth(260.0f);
        ImGui::SliderInt(
            "Duree buff (min)",
            &g_buffMinutes,
            kBuffMinMinutes,
            kBuffMaxMinutes,
            "%d min",
            ImGuiSliderFlags_AlwaysClamp
        );

        g_buffMinutes = std::clamp(g_buffMinutes, kBuffMinMinutes, kBuffMaxMinutes);

        ImGui::SameLine();
        ImGui::TextDisabled("(1 min a 1 jour)");

        if (!g_playerOk || !GetBuffArrays(a) || !ReadBuffArrays(a, types, times))
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
                "Tableaux de buffs introuvables (entre dans un monde)"
            );
            return;
        }

        filter.Draw("Filtre", 180.0f);

        ImGui::SameLine();

        if (ImGui::Button("Remove all buffs"))
            DelAllBuffs();

        if (!ImGui::BeginChild("##bufflist", ImVec2(0.0f, 0.0f), false))
        {
            ImGui::EndChild();
            return;
        }

        const ImGuiTableFlags flags =
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerV;

        const int giveTicks = g_buffMinutes * 60 * 60;

        for (int cat = 0; cat < CAT_COUNT; ++cat)
        {
            bool any = false;

            for (const BuffEntry& b : g_buffList)
            {
                if (b.category == cat && filter.PassFilter(b.name))
                {
                    any = true;
                    break;
                }
            }

            if (!any)
                continue;

            if (filter.IsActive())
                ImGui::SetNextItemOpen(true, ImGuiCond_Always);

            if (!ImGui::CollapsingHeader(g_categoryNames[cat]))
                continue;

            char tableId[32];
            std::snprintf(tableId, sizeof(tableId), "##buffs_%d", cat);

            if (!ImGui::BeginTable(tableId, 3, flags))
                continue;

            ImGui::TableSetupColumn("Buff", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Action", ImGuiTableColumnFlags_WidthFixed, 150.0f);
            ImGui::TableSetupColumn("Restant", ImGuiTableColumnFlags_WidthFixed, 80.0f);

            for (const BuffEntry& b : g_buffList)
            {
                if (b.category != cat || !filter.PassFilter(b.name))
                    continue;

                const int slot = FindBuffSlot(a, types, b.id);
                const bool active = slot >= 0;

                ImGui::PushID(b.id);

                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%s (%d)", b.name, b.id);

                if (ImGui::IsItemHovered())
                    ImGui::SetTooltip("%s", b.desc);

                ImGui::TableSetColumnIndex(1);

                if (ImGui::Button("Give"))
                    AddBuff(b.id, giveTicks);

                ImGui::SameLine();

                ImGui::BeginDisabled(!active);

                if (ImGui::Button("Remove"))
                    DelBuff(b.id);

                ImGui::EndDisabled();

                ImGui::TableSetColumnIndex(2);

                if (!active)
                {
                    ImGui::TextDisabled("-");
                }
                else if (times[slot] >= kInfiniteTicks / 2)
                {
                    ImGui::TextUnformatted("Infini");
                }
                else
                {
                    const int sec = times[slot] / 60;
                    ImGui::Text("%d:%02d", sec / 60, sec % 60);
                }

                ImGui::PopID();
            }

            ImGui::EndTable();
        }

        ImGui::EndChild();
    }

    void DrawTeleportTab()
    {
        if (!g_teleportInit)
        {
            for (int i = 0; i < kTeleportSlots; ++i)
            {
                std::snprintf(g_teleport[i].label, kTeleportLabelSize, "Position %d", i + 1);
                g_teleport[i].pos = Vector2{ 0.0f, 0.0f };
            }

            g_teleportInit = true;
        }

        Vector2 current{};
        const bool hasPos = g_playerOk && ReadPosition(current);

        if (hasPos)
            ImGui::Text("Position actuelle : X %.1f   Y %.1f", current.x, current.y);
        else
            ImGui::TextColored(
                ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
                "Position introuvable (entre dans un monde)"
            );

        ImGui::TextDisabled("Save : enregistre la position actuelle | Load : se teleporte (desactive si X = 0 et Y = 0)");

        const ImGuiTableFlags flags =
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerV;

        if (!ImGui::BeginTable("##teleport", 5, flags, ImVec2(0.0f, 0.0f)))
            return;

        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Nom", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("X", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Y", ImGuiTableColumnFlags_WidthFixed, 80.0f);
        ImGui::TableSetupColumn("Save", ImGuiTableColumnFlags_WidthFixed, 48.0f);
        ImGui::TableSetupColumn("Load", ImGuiTableColumnFlags_WidthFixed, 48.0f);
        ImGui::TableHeadersRow();

        for (int i = 0; i < kTeleportSlots; ++i)
        {
            TeleportSlot& s = g_teleport[i];

            ImGui::PushID(i);

            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputText("##label", s.label, kTeleportLabelSize);

            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputFloat("##x", &s.pos.x, 0.0f, 0.0f, "%.1f");

            ImGui::TableSetColumnIndex(2);
            ImGui::SetNextItemWidth(-FLT_MIN);
            ImGui::InputFloat("##y", &s.pos.y, 0.0f, 0.0f, "%.1f");

            ImGui::TableSetColumnIndex(3);

            ImGui::BeginDisabled(!hasPos);

            if (ImGui::Button("Save"))
            {
                Vector2 now{};

                if (ReadPosition(now))
                    s.pos = now;
            }

            ImGui::EndDisabled();

            ImGui::TableSetColumnIndex(4);

            const bool empty = s.pos.x == 0.0f && s.pos.y == 0.0f;

            ImGui::BeginDisabled(!g_playerOk || empty);

            if (ImGui::Button("Load"))
                WritePosition(s.pos);

            ImGui::EndDisabled();

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    constexpr int kInventoryColumns = 10;

    int g_selectedSlot = 0;
    int g_selectedItem = ItemDB::FIRST_ID;
    int g_giveStack = 1;

    // Adresse de Player.inventory[slot]. Relue a chaque fois : le GC peut deplacer les objets
    std::uintptr_t GetItemAddress(int slot)
    {
        const std::uintptr_t p = g_player;

        if (!p || slot < 0 || slot >= Player::INVENTORY_SLOTS)
            return 0;

        std::uint32_t array = 0;

        if (!SafeRead(p + Player::INVENTORY, &array, sizeof(array)) || !array)
            return 0;

        int len = 0;

        if (!SafeRead(array + Player::ARRAY_LENGTH, &len, sizeof(len)) ||
            len < Player::INVENTORY_SLOTS || len > 128)
            return 0;

        std::uint32_t item = 0;

        if (!SafeRead(array + Player::ARRAY_DATA + slot * sizeof(item), &item, sizeof(item)))
            return 0;

        return item;
    }

    bool ReadSlot(int slot, int& type, int& stack)
    {
        const std::uintptr_t item = GetItemAddress(slot);

        return item &&
            SafeRead(item + Item::TYPE, &type, sizeof(type)) &&
            SafeRead(item + Item::STACK, &stack, sizeof(stack));
    }

    bool WriteItem(int slot, const ItemStats& stats, int stack)
    {
        const std::uintptr_t item = GetItemAddress(slot);

        if (!item)
            return false;

        std::uint8_t img[Item::FIELDS_SIZE] = {};

        if (!SafeRead(item + Item::FIELDS_BEGIN, img, sizeof(img)))
            return false;

        Item::Apply(img, stats, stack);

        // type = 0 pendant l'ecriture pour que le jeu ne voie pas un item a moitie ecrit
        const int air = 0;

        return SafeWrite(item + Item::TYPE, &air, sizeof(air)) &&
            SafeWrite(item + Item::FIELDS_BEGIN, img, sizeof(img)) &&
            SafeWrite(item + Item::TYPE, &stats.type, sizeof(stats.type));
    }

    bool GiveItem(int slot, int id, int stack)
    {
        ItemStats stats;

        if (!ItemDB::Get(id, stats))
            return false;

        return WriteItem(slot, stats, std::clamp(stack, 1, stats.maxStack));
    }

    bool ClearSlot(int slot)
    {
        return WriteItem(slot, ItemStats{}, 0);
    }

    void DrawInventoryGrid()
    {
        const float spacing = ImGui::GetStyle().ItemSpacing.x;
        const float width =
            (ImGui::GetContentRegionAvail().x - spacing * (kInventoryColumns - 1)) / kInventoryColumns;

        const ImVec2 size(width, ImGui::GetTextLineHeight() * 2.0f + 6.0f);

        for (int slot = 0; slot < Player::INVENTORY_SLOTS; ++slot)
        {
            int type = 0;
            int stack = 0;

            const bool ok = ReadSlot(slot, type, stack);
            const bool empty = !ok || type == 0 || stack <= 0;
            const bool selected = slot == g_selectedSlot;

            char label[48];

            if (empty)
                std::snprintf(label, sizeof(label), "[%d]\n-##slot%d", slot, slot);
            else
                std::snprintf(label, sizeof(label), "[%d]\n#%d##slot%d", slot, type, slot);

            if (slot % kInventoryColumns != 0)
                ImGui::SameLine();

            if (selected)
                ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.85f, 0.55f, 0.10f, 1.0f));

            if (ImGui::Button(label, size))
                g_selectedSlot = slot;

            if (selected)
                ImGui::PopStyleColor();

            if (ImGui::IsItemHovered())
            {
                if (empty)
                    ImGui::SetTooltip("Slot %d : vide", slot);
                else
                    ImGui::SetTooltip("Slot %d : %s (%d) x%d", slot, ItemDB::Name(type), type, stack);
            }
        }
    }

    void DrawItemTab()
    {
        static ImGuiTextFilter filter;

        int type = 0;
        int stack = 0;

        if (!g_playerOk || !ReadSlot(g_selectedSlot, type, stack))
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
                "Inventaire introuvable (entre dans un monde)"
            );
            return;
        }

        DrawInventoryGrid();

        ImGui::Separator();

        if (type == 0 || stack <= 0)
            ImGui::Text("Slot %d : vide", g_selectedSlot);
        else
            ImGui::Text("Slot %d : %s (%d) x%d", g_selectedSlot, ItemDB::Name(type), type, stack);

        ItemStats chosen;
        ItemDB::Get(g_selectedItem, chosen);

        ImGui::SetNextItemWidth(120.0f);
        ImGui::InputInt("Quantite", &g_giveStack);
        g_giveStack = std::clamp(g_giveStack, 1, chosen.maxStack);

        ImGui::SameLine();

        if (ImGui::Button("Give"))
            GiveItem(g_selectedSlot, g_selectedItem, g_giveStack);

        ImGui::SameLine();

        if (ImGui::Button("Vider le slot"))
            ClearSlot(g_selectedSlot);

        ImGui::Text("Item choisi : %s (%d)", ItemDB::Name(g_selectedItem), g_selectedItem);

        filter.Draw("Filtre##item", 180.0f);

        if (ImGui::BeginChild("##itemlist", ImVec2(0.0f, 0.0f), true))
        {
            for (int id = ItemDB::FIRST_ID; id <= ItemDB::LAST_ID; ++id)
            {
                char label[64];
                std::snprintf(label, sizeof(label), "%d - %s", id, ItemDB::Name(id));

                if (!filter.PassFilter(label))
                    continue;

                if (ImGui::Selectable(label, id == g_selectedItem))
                    g_selectedItem = id;
            }
        }

        ImGui::EndChild();
    }

    void DrawTimeControls()
    {
        double time = 0.0;
        bool isDay = false;

        const bool ok = ReadWorldTime(time, isDay);

        if (ok)
        {
            const int seconds =
                ((isDay ? kDawnSeconds : kDuskSeconds) + static_cast<int>(time)) % kSecondsPerDay;

            const int hour24 = seconds / 3600;
            const int hour12 = (hour24 % 12 == 0) ? 12 : hour24 % 12;

            ImGui::Text(
                "Heure actuelle : %d:%02d %s (%s)",
                hour12,
                (seconds / 60) % 60,
                hour24 >= 12 ? "PM" : "AM",
                isDay ? "jour" : "nuit"
            );
        }
        else
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.3f, 0.3f, 1.0f),
                "Heure introuvable (adresse ou valeur invalide)"
            );
        }

        ImGui::BeginDisabled(!ok);

        if (ImGui::Button("Aube"))
            SetWorldTime(0.0, true);

        ImGui::SameLine();

        if (ImGui::Button("Midi"))
            SetWorldTime(27000.0, true);

        ImGui::SameLine();

        if (ImGui::Button("Crepuscule"))
            SetWorldTime(0.0, false);

        ImGui::SameLine();

        if (ImGui::Button("Minuit"))
            SetWorldTime(16200.0, false);

        ImGui::Spacing();
        ImGui::TextUnformatted("Heure personnalisee (HH:MM AM/PM)");

        ImGui::SetNextItemWidth(60.0f);
        ImGui::InputInt("##hour", &g_clockHour, 0, 0);
        g_clockHour = std::clamp(g_clockHour, 1, 12);

        ImGui::SameLine();
        ImGui::TextUnformatted(":");
        ImGui::SameLine();

        ImGui::SetNextItemWidth(60.0f);
        ImGui::InputInt("##minute", &g_clockMinute, 0, 0);
        g_clockMinute = std::clamp(g_clockMinute, 0, 59);

        ImGui::SameLine();

        ImGui::SetNextItemWidth(70.0f);
        ImGui::Combo("##ampm", &g_clockPm, "AM\0PM\0");

        ImGui::SameLine();

        if (ImGui::Button("Appliquer"))
            SetWorldClock(g_clockHour, g_clockMinute, g_clockPm == 1);

        ImGui::EndDisabled();
    }

    void RenderMenu()
    {
        if (!g_menuVisible)
            return;

        ImGui::SetNextWindowPos(
            ImVec2(30.0f, 30.0f),
            ImGuiCond_FirstUseEver
        );

        ImGui::SetNextWindowSize(
            ImVec2(600.0f, 620.0f),
            ImGuiCond_FirstUseEver
        );

        ImGui::SetNextWindowSizeConstraints(
            ImVec2(340.0f, 220.0f),
            ImVec2(FLT_MAX, FLT_MAX)
        );

        ImGui::Begin(
            "Terraria Overlay",
            nullptr,
            ImGuiWindowFlags_NoCollapse
        );

        g_menuPos = ImGui::GetWindowPos();
        g_menuSize = ImGui::GetWindowSize();
        g_menuRectValid = true;

        if (ImGui::BeginTabBar("##tabs"))
        {
            if (ImGui::BeginTabItem("Stats"))
            {
                DrawPlayerStatus();

                ImGui::Separator();

                DrawIntList("##stats", g_stats);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Weapon"))
            {
                if (global::removeAmmoaddrss)
                {
                    ImGui::Checkbox("Infinite Ammo", &g_infiniteAmmo);
                }
                else
                {
                    ImGui::TextDisabled("PickAmmo non trouve (signature)");
                }

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Item"))
            {
                DrawItemTab();

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Buffs"))
            {
                DrawBuffsTab();

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Teleportation"))
            {
                DrawTeleportTab();

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Misc"))
            {
                for (BoolFeature& f : g_misc)
                    ImGui::Checkbox(f.name, &f.enabled);

                ImGui::EndTabItem();
            }

            if (ImGui::BeginTabItem("Monde"))
            {
                if (global::fastTime)
                {
                    ImGui::Checkbox("Temps accelere (fastForwardTime)", &g_fastTime);
                }
                else
                {
                    ImGui::TextDisabled("fastForwardTime non trouve (signature)");
                }

                ImGui::Separator();

                DrawTimeControls();

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }

    void GLFWErrorCallback(int error, const char* description)
    {
        std::cerr
            << "[GLFW] Error "
            << error
            << ": "
            << description
            << std::endl;
    }

    bool Initialize()
    {
        glfwSetErrorCallback(GLFWErrorCallback);

        if (!glfwInit())
        {
            std::cerr << "[MENU] GLFW initialization failed." << std::endl;
            return false;
        }

        GLFWmonitor* monitor = glfwGetPrimaryMonitor();

        if (!monitor)
        {
            std::cerr << "[MENU] Monitor not found." << std::endl;
            glfwTerminate();
            return false;
        }

        const GLFWvidmode* mode = glfwGetVideoMode(monitor);

        if (!mode)
        {
            std::cerr << "[MENU] Video mode not found." << std::endl;
            glfwTerminate();
            return false;
        }

        const int winWidth = mode->width;
        const int winHeight = mode->height - 1;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

        glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
        glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);

        glfwWindowHint(GLFW_RED_BITS, 8);
        glfwWindowHint(GLFW_GREEN_BITS, 8);
        glfwWindowHint(GLFW_BLUE_BITS, 8);
        glfwWindowHint(GLFW_ALPHA_BITS, 8);

        g_window = glfwCreateWindow(
            winWidth,
            winHeight,
            "Terraria Overlay",
            nullptr,
            nullptr
        );

        if (!g_window)
        {
            std::cerr << "[MENU] Window creation failed." << std::endl;
            glfwTerminate();
            return false;
        }

        glfwSetWindowPos(g_window, 0, 0);

        glfwMakeContextCurrent(g_window);

        glfwSwapInterval(1);

        g_hwnd = glfwGetWin32Window(g_window);

        if (!g_hwnd)
        {
            std::cerr << "[MENU] HWND not found." << std::endl;

            glfwDestroyWindow(g_window);
            g_window = nullptr;

            glfwTerminate();
            return false;
        }

        SetWindowPos(
            g_hwnd,
            HWND_TOPMOST,
            0,
            0,
            winWidth,
            winHeight,
            SWP_NOACTIVATE
        );

        int alphaBits = 0;

        glGetIntegerv(GL_ALPHA_BITS, &alphaBits);



        IMGUI_CHECKVERSION();

        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();

        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.GrabRounding = 4.0f;

        if (!ImGui_ImplGlfw_InitForOpenGL(g_window, true))
        {
            std::cerr << "[MENU] ImGui GLFW initialization failed." << std::endl;

            ImGui::DestroyContext();
            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;

            glfwTerminate();
            return false;
        }

        if (!ImGui_ImplOpenGL3_Init("#version 130"))
        {
            std::cerr << "[MENU] ImGui OpenGL initialization failed." << std::endl;

            ImGui_ImplGlfw_Shutdown();
            ImGui::DestroyContext();

            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;

            glfwTerminate();
            return false;
        }

        SetClickThrough(true);
        SetMenuVisible(kStartVisible);


        return true;
    }

    void Render()
    {
        glfwPollEvents();

        HandleInsertKey();

        if (glfwWindowShouldClose(g_window))
        {
            g_stopRequested = true;
            return;
        }

        UpdateClickThrough();

        if (g_menuVisible)
        {
            POINT pt{};
            GetCursorPos(&pt);
            ScreenToClient(g_hwnd, &pt);

            ImGui::GetIO().AddMousePosEvent(
                static_cast<float>(pt.x),
                static_cast<float>(pt.y)
            );
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();

        ImGui::NewFrame();

        RenderMenu();

        ImGui::Render();

        int width = 0;
        int height = 0;

        glfwGetFramebufferSize(g_window, &width, &height);

        glViewport(0, 0, width, height);

        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(g_window);
    }

    void Shutdown()
    {
        if (g_window)
        {
            ImGui_ImplOpenGL3_Shutdown();
            ImGui_ImplGlfw_Shutdown();

            ImGui::DestroyContext();

            glfwDestroyWindow(g_window);

            g_window = nullptr;
            g_hwnd = nullptr;
        }

        glfwTerminate();

        g_clickThrough = -1;
        g_menuRectValid = false;


    }
}

namespace Menu
{
    void Run()
    {
        if (g_running.exchange(true))
            return;

        g_stopRequested = false;

        if (!Initialize())
        {
            g_running = false;
            return;
        }

        std::thread worker(WorkerLoop);

        while (!g_stopRequested)
        {
            Render();
        }

        worker.join();

        if (g_infiniteAmmoWas)
        {
            g_infiniteAmmo = false;
            ApplyAmmo();
        }

        Shutdown();

        g_running = false;
    }

    void Stop()
    {
        g_stopRequested = true;
    }
}