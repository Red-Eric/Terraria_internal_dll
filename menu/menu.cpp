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

    // Fenetre (Terraria) qui avait le focus avant l'ouverture du menu
    HWND g_prevForeground = nullptr;

    std::atomic<bool> g_running = false;
    std::atomic<bool> g_stopRequested = false;

    bool g_menuVisible = false;

    // Etat actuel du click-through (-1 = inconnu, force la 1ere application)
    int g_clickThrough = -1;

    // Rectangle du menu ImGui (coordonnees client, mis a jour a chaque frame)
    bool   g_menuRectValid = false;
    ImVec2 g_menuPos = ImVec2(0.0f, 0.0f);
    ImVec2 g_menuSize = ImVec2(0.0f, 0.0f);

    // Marge autour du menu (pour attraper les bords de redimensionnement)
    constexpr float kMenuHoverPadding = 8.0f;

    // Mettre true pour tester : le menu est visible des le lancement
    constexpr bool kStartVisible = true;

    // =====================================================
    // ACCES MEMOIRE SECURISE (SEH)
    // =====================================================
    // Pas de destructeur C++ dans ces fonctions : __try/__except OK.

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

    // =====================================================
    // PLAYER
    // =====================================================
    // Types d'apres le code source de Terraria :
    //  - ghost -> bool (1 octet)
    //  - stats, regen, crits -> int (4 octets)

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

    // Recupere le pointeur Player et verifie qu'il est lisible / coherent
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

    // =====================================================
    // BUFFS (tableaux int[] .NET)
    // =====================================================
    //   buffType = *(Player + 0xC8)  -> int[44]  (0 = slot libre)
    //   buffTime = *(Player + 0xCC)  -> int[44]  (60 ticks = 1 seconde)
    //   longueur en +0x4, elements a partir de +0x8

    constexpr int kMaxBuffSlots = 64; // taille max des buffers locaux

    struct BuffArrays
    {
        std::uintptr_t typeData; // adresse du 1er element de buffType
        std::uintptr_t timeData; // adresse du 1er element de buffTime
        int len;                 // nombre de slots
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

    // Ajoute (ou rafraichit) un buff avec une duree en ticks
    bool AddBuff(int id, int ticks)
    {
        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

        if (!GetBuffArrays(a) || !ReadBuffArrays(a, types, times))
            return false;

        int slot = FindBuffSlot(a, types, id);

        if (slot < 0)
            slot = FindBuffSlot(a, types, 0); // 1er slot libre

        if (slot < 0)
            return false; // plus de place

        const std::uintptr_t off = static_cast<std::uintptr_t>(slot) * sizeof(int);

        // Le temps d'abord, puis le type : sinon le jeu pourrait voir un
        // buff avec une duree de 0 et le supprimer aussitot.
        return SafeWrite(a.timeData + off, &ticks, sizeof(int)) &&
            SafeWrite(a.typeData + off, &id, sizeof(int));
    }

    // Change seulement la duree d'un buff deja present
    bool SetBuffTime(int id, int ticks)
    {
        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

        if (!GetBuffArrays(a) || !ReadBuffArrays(a, types, times))
            return false;

        const int slot = FindBuffSlot(a, types, id);

        if (slot < 0)
            return false;

        return SafeWrite(
            a.timeData + static_cast<std::uintptr_t>(slot) * sizeof(int),
            &ticks,
            sizeof(int)
        );
    }

    // Retire un buff et decale les suivants (comme le fait le jeu)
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

    struct BuffEntry
    {
        int id;
        const char* name;    // nom du wiki
        const char* desc;    // description (infobulle)
        int seconds;         // duree choisie (secondes), 60 ticks = 1 s
    };

    BuffEntry g_buffList[] =
    {
        {  1, "ObsidianSkin",    "Immunite a la lave et aux blocs de feu", 60 },
        {  2, "Regeneration",    "Regeneration de vie", 60 },
        {  3, "Swiftness",       "+25 % vitesse de deplacement", 60 },
        {  4, "Gills",           "Permet de respirer sous l'eau", 60 },
        {  5, "Ironskin",        "+8 defense", 60 },
        {  6, "ManaRegeneration","Augmente la regeneration de mana", 60 },
        {  7, "MagicPower",      "+20 % degats magiques", 60 },
        {  8, "Featherfall",     "Chute ralentie et controle de la gravite", 60 },
        {  9, "Spelunker",       "Revele les minerais et tresors", 60 },
        { 10, "Invisibility",    "Reduit la visibilite aupres des ennemis", 60 },
        { 11, "Shine",           "Emet de la lumiere", 60 },
        { 12, "NightOwl",        "Augmente la portee de vision nocturne", 60 },
        { 13, "Battle",          "Augmente le taux d'apparition des ennemis", 60 },
        { 14, "Thorns",          "Renvoie les degats aux attaquants au corps-a-corps", 60 },
        { 15, "WaterWalking",    "Permet de marcher sur les liquides", 60 },
        { 16, "Archery",         "Ameliore les degats et la vitesse des fleches", 60 },
        { 17, "Hunter",          "Revele les ennemis", 60 },
        { 18, "Gravitation",     "Permet d'inverser la gravite", 60 },
        { 26, "WellFed",         "Bonus generaux de statistiques", 60 },
        { 28, "Werewolf",        "Bonus de statistiques pendant la nuit", 60 },
        { 29, "Clairvoyance",    "Bonus de statistiques magiques", 60 },
        { 34, "Merfolk",         "Permet de nager librement sous l'eau", 60 },
        { 43, "PaladinsShield",  "Buff associe au Bouclier du Paladin", 60 },
        { 48, "Honey",           "Ameliore la regeneration de vie", 60 },
        { 58, "RapidHealing",    "Augmente fortement la regeneration de vie", 60 },
        { 59, "ShadowDodge",     "Permet d'esquiver une attaque", 60 },
        { 60, "LeafCrystal",     "Attaque automatiquement les ennemis proches", 60 },
        { 62, "IceBarrier",      "Reduit les degats recus de 25 %", 60 },
        { 63, "Panic",           "Augmente la vitesse de deplacement", 60 },
    };

    constexpr int kMinBuffSeconds = 1;
    constexpr int kMaxBuffSeconds = 3600;

    // =====================================================
    // FONCTIONNALITES (stats / misc)
    // =====================================================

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
        bool enabled;
        int value;
        int minV;
        int maxV;                    // maximum fixe (wiki Terraria)
        std::uintptr_t dynMaxOffset; // si != 0 : le max = valeur lue en direct a cet offset
    };

#define BF(label, off) { label, off, false, false }
#define INTF(label, off, val, mn, mx, dyn) { label, off, false, val, mn, mx, dyn }

    // ---------- STATS (int, sliders de 0 au max) ----------
    // Maximums d'apres le wiki Terraria :
    //  - Vie max : 500 (base), 600 (finale, avec bonus)
    //  - Mana max : 200 (base), 400 (final, avec bonus)
    //  - Crit : 100 %
    //  - Defense / regen : valeurs raisonnables en jeu
    // La vie et le mana "actuels" ont comme max la valeur finale lue en direct.
    // Les valeurs de vie commencent a 1 (0 tuerait le joueur).
    IntFeature g_stats[] =
    {
        INTF("Defense",                 Player::STAT_DEFENSE,     100, 0, 999, 0),
        INTF("Vie actuelle",            Player::STAT_LIFE,        500, 1, 600, Player::STAT_LIFE_MAX2),
        INTF("Vie max (base)",          Player::STAT_LIFE_MAX,    500, 1, 500, 0),
        INTF("Vie max (finale)",        Player::STAT_LIFE_MAX2,   500, 1, 600, 0),
        INTF("Mana actuel",             Player::STAT_MANA,        200, 0, 400, Player::STAT_MANA_MAX2),
        INTF("Mana max (base)",         Player::STAT_MANA_MAX,    200, 0, 200, 0),
        INTF("Mana max (final)",        Player::STAT_MANA_MAX2,   200, 0, 400, 0),
        INTF("Regen vie",               Player::LIFE_REGEN,       20,  0, 100, 0),
        INTF("Regen mana",              Player::MANA_REGEN,       20,  0, 100, 0),
        INTF("Crit corps a corps (%)",  Player::MELEE_CRIT,       100, 0, 100, 0),
        INTF("Crit magique (%)",        Player::MAGIC_CRIT,       100, 0, 100, 0),
        INTF("Crit distance (%)",       Player::RANGED_CRIT,      100, 0, 100, 0),
    };

    // ---------- MISC (bool) ----------
    BoolFeature g_misc[] =
    {
        BF("Mode fantome (ghost)", Player::GHOST),
    };

#undef BF
#undef INTF

    // Monde : Main.fastForwardTime
    bool g_fastTime = false;
    bool g_fastTimeWas = false;

    // =====================================================
    // APPLICATION DES FONCTIONNALITES (thread dedie)
    // =====================================================
    // Terraria remet beaucoup de ces champs a zero a chaque tick
    // (ResetEffects) : on les reecrit tres souvent depuis un thread
    // separe, pas seulement a chaque frame de l'overlay.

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

    void ApplyIntList(IntFeature* list, std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            const IntFeature& f = list[i];

            if (f.enabled)
                WriteInt(f.offset, f.value);
        }
    }

    void ApplyAll()
    {
        RefreshPlayer();

        if (!g_playerOk)
            return;

        ApplyBoolList(g_misc, std::size(g_misc));
        ApplyIntList(g_stats, std::size(g_stats));

        // Main.fastForwardTime (champ statique, adresse trouvee par signature)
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

    // =====================================================
    // CLICK THROUGH
    // =====================================================

    void SetClickThrough(bool enabled)
    {
        if (!g_hwnd)
            return;

        // Ne rien faire si l'etat n'a pas change (evite le scintillement)
        if (g_clickThrough == (enabled ? 1 : 0))
            return;

        g_clickThrough = enabled ? 1 : 0;

        LONG_PTR exStyle = GetWindowLongPtr(g_hwnd, GWL_EXSTYLE);

        // Toujours layered (sinon fenetre noire)
        exStyle |= WS_EX_LAYERED;

        if (enabled)
            exStyle |= WS_EX_TRANSPARENT;
        else
            exStyle &= ~WS_EX_TRANSPARENT;

        SetWindowLongPtr(g_hwnd, GWL_EXSTYLE, exStyle);

        // OBLIGATOIRE avec WS_EX_LAYERED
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

    // Decide a chaque frame si les clics traversent vers le jeu :
    //  - menu cache                      -> traverse
    //  - souris sur le menu / drag actif -> capte
    //  - souris ailleurs                 -> traverse (le jeu recoit le clic et le focus)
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

        // Pendant un drag / resize, on reste capture meme si la souris
        // sort momentanement du rectangle
        const ImGuiIO& io = ImGui::GetIO();

        const bool dragging =
            io.WantCaptureMouse &&
            (io.MouseDown[0] || io.MouseDown[1]);

        SetClickThrough(!(overMenu || dragging));
    }

    // =====================================================
    // MENU VISIBILITY
    // =====================================================

    void SetMenuVisible(bool visible)
    {
        if (visible && !g_menuVisible)
        {
            // Memorise la fenetre active (Terraria) pour lui rendre le focus apres
            HWND fg = GetForegroundWindow();
            g_prevForeground = (fg != g_hwnd) ? fg : nullptr;
        }

        g_menuVisible = visible;

        if (!g_window)
            return;

        glfwSetInputMode(g_window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

        if (visible)
        {
            // Sans focus, ImGui ne recoit pas le clavier au debut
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

    // =====================================================
    // INSERT KEY
    // =====================================================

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

    // =====================================================
    // WIDGETS
    // =====================================================

    // Tableau : [x] nom | slider 0 -> max
    //
    // Tout est automatique :
    //  - case decochee : le slider suit la valeur reelle du jeu en direct
    //  - toucher au slider : la case se coche toute seule et la valeur est imposee
    //  - decocher la case : on revient a la valeur du jeu
    // Precision : Ctrl + clic sur un slider pour taper la valeur exacte.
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

            // Maximum effectif : fixe, ou lu en direct (ex: vie actuelle <= vie finale)
            int hi = f.maxV;

            if (f.dynMaxOffset)
            {
                int live = 0;

                if (ReadInt(f.dynMaxOffset, live) && live > f.minV)
                    hi = live;
            }

            if (hi <= f.minV)
                hi = f.minV + 1;

            // Non impose : le slider affiche la valeur reelle du jeu
            if (!f.enabled)
            {
                int current = 0;

                if (ReadInt(f.offset, current))
                    f.value = std::clamp(current, f.minV, hi);
            }

            ImGui::TableNextRow();

            ImGui::TableSetColumnIndex(0);
            ImGui::Checkbox(f.name, &f.enabled);

            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-FLT_MIN);

            if (ImGui::SliderInt("##value", &f.value, f.minV, hi, "%d", ImGuiSliderFlags_AlwaysClamp))
                f.enabled = true; // toucher au slider impose la valeur

            f.value = std::clamp(f.value, f.minV, hi);

            ImGui::PopID();
        }

        ImGui::EndTable();
    }

    // Onglet Buffs : la case suit l'etat REEL du buff dans le jeu
    //  - cocher   : applique le buff avec la duree du slider
    //  - decocher : retire le buff
    //  - slider   : change la duree (appliquee tout de suite si le buff est actif)
    void DrawBuffsTab()
    {
        static ImGuiTextFilter filter;

        BuffArrays a{};
        int types[kMaxBuffSlots] = {};
        int times[kMaxBuffSlots] = {};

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
        ImGui::TextDisabled("Ctrl + clic : duree exacte");

        const ImGuiTableFlags flags =
            ImGuiTableFlags_ScrollY |
            ImGuiTableFlags_RowBg |
            ImGuiTableFlags_BordersInnerV;

        if (!ImGui::BeginTable("##buffs", 3, flags, ImVec2(0.0f, 0.0f)))
            return;

        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Buff", ImGuiTableColumnFlags_WidthFixed, 190.0f);
        ImGui::TableSetupColumn("Duree", ImGuiTableColumnFlags_WidthStretch);
        ImGui::TableSetupColumn("Restant", ImGuiTableColumnFlags_WidthFixed, 64.0f);
        ImGui::TableHeadersRow();

        for (BuffEntry& b : g_buffList)
        {
            if (!filter.PassFilter(b.name))
                continue;

            const int slot = FindBuffSlot(a, types, b.id);
            const bool active = slot >= 0;

            ImGui::PushID(b.id);

            ImGui::TableNextRow();

            // --- Case : etat reel du buff ---
            ImGui::TableSetColumnIndex(0);

            char label[96];
            std::snprintf(label, sizeof(label), "%s (%d)", b.name, b.id);

            bool on = active;

            if (ImGui::Checkbox(label, &on))
            {
                if (on)
                    AddBuff(b.id, b.seconds * 60);
                else
                    DelBuff(b.id);
            }

            if (ImGui::IsItemHovered())
                ImGui::SetTooltip("%s", b.desc);

            // --- Slider de duree (secondes) ---
            ImGui::TableSetColumnIndex(1);
            ImGui::SetNextItemWidth(-FLT_MIN);

            if (ImGui::SliderInt(
                "##seconds",
                &b.seconds,
                kMinBuffSeconds,
                kMaxBuffSeconds,
                "%d s",
                ImGuiSliderFlags_Logarithmic | ImGuiSliderFlags_AlwaysClamp))
            {
                if (active)
                    SetBuffTime(b.id, b.seconds * 60);
            }

            b.seconds = std::clamp(b.seconds, kMinBuffSeconds, kMaxBuffSeconds);

            // --- Temps restant ---
            ImGui::TableSetColumnIndex(2);

            if (active)
                ImGui::Text("%d s", times[slot] / 60);
            else
                ImGui::TextDisabled("-");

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

    // =====================================================
    // IMGUI MENU
    // =====================================================

    void RenderMenu()
    {
        if (!g_menuVisible)
            return;

        // Position / taille initiales seulement : ensuite l'utilisateur
        // peut deplacer (drag sur la barre de titre) et redimensionner
        // (coin bas-droit ou bords) la fenetre
        ImGui::SetNextWindowPos(
            ImVec2(30.0f, 30.0f),
            ImGuiCond_FirstUseEver
        );

        ImGui::SetNextWindowSize(
            ImVec2(540.0f, 420.0f),
            ImGuiCond_FirstUseEver
        );

        // Taille minimale
        ImGui::SetNextWindowSizeConstraints(
            ImVec2(340.0f, 220.0f),
            ImVec2(FLT_MAX, FLT_MAX)
        );

        ImGui::Begin(
            "Terraria Overlay",
            nullptr,
            ImGuiWindowFlags_NoCollapse
        );

        // Memorise le rectangle du menu pour le click-through
        g_menuPos = ImGui::GetWindowPos();
        g_menuSize = ImGui::GetWindowSize();
        g_menuRectValid = true;

        if (ImGui::BeginTabBar("##tabs"))
        {
            // ---------------- OVERLAY ----------------
            if (ImGui::BeginTabItem("Overlay"))
            {
                ImGui::Text("Terraria External Overlay");
                ImGui::Separator();

                DrawPlayerStatus();

                ImGui::Spacing();
                ImGui::BulletText("INSERT : afficher / cacher le menu");
                ImGui::BulletText("RIGHT SHIFT : decharger la DLL");
                ImGui::BulletText("Clique hors du menu : le clic va au jeu");

                ImGui::Spacing();

                if (ImGui::Button("Hide menu"))
                    SetMenuVisible(false);

                ImGui::EndTabItem();
            }

            // ---------------- STATS ----------------
            if (ImGui::BeginTabItem("Stats"))
            {
                DrawPlayerStatus();

                ImGui::Separator();

                DrawIntList("##stats", g_stats);

                ImGui::EndTabItem();
            }

            // ---------------- BUFFS ----------------
            if (ImGui::BeginTabItem("Buffs"))
            {
                DrawBuffsTab();

                ImGui::EndTabItem();
            }

            // ---------------- MISC ----------------
            if (ImGui::BeginTabItem("Misc"))
            {
                for (BoolFeature& f : g_misc)
                    ImGui::Checkbox(f.name, &f.enabled);

                ImGui::EndTabItem();
            }

            // ---------------- MONDE ----------------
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

                ImGui::EndTabItem();
            }

            ImGui::EndTabBar();
        }

        ImGui::End();
    }

    // =====================================================
    // GLFW ERROR CALLBACK
    // =====================================================

    void GLFWErrorCallback(int error, const char* description)
    {
        std::cerr
            << "[GLFW] Error "
            << error
            << ": "
            << description
            << std::endl;
    }

    // =====================================================
    // INITIALIZE
    // =====================================================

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

        // IMPORTANT : 1 pixel de moins en hauteur, sinon DWM le traite comme
        // du plein ecran et desactive la transparence (=> ecran noir)
        const int winWidth = mode->width;
        const int winHeight = mode->height - 1;

        // OpenGL 3.0
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_ANY_PROFILE);

        // Transparent framebuffer
        glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE);

        // Window configuration
        glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);
        glfwWindowHint(GLFW_FLOATING, GLFW_TRUE);
        glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);
        glfwWindowHint(GLFW_FOCUS_ON_SHOW, GLFW_FALSE);

        glfwWindowHint(GLFW_RED_BITS, 8);
        glfwWindowHint(GLFW_GREEN_BITS, 8);
        glfwWindowHint(GLFW_BLUE_BITS, 8);
        glfwWindowHint(GLFW_ALPHA_BITS, 8);

        // Create overlay window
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

        // Native Windows HWND
        g_hwnd = glfwGetWin32Window(g_window);

        if (!g_hwnd)
        {
            std::cerr << "[MENU] HWND not found." << std::endl;

            glfwDestroyWindow(g_window);
            g_window = nullptr;

            glfwTerminate();
            return false;
        }

        // Always on top
        SetWindowPos(
            g_hwnd,
            HWND_TOPMOST,
            0,
            0,
            winWidth,
            winHeight,
            SWP_NOACTIVATE
        );

        // Check framebuffer alpha
        int alphaBits = 0;

        glGetIntegerv(GL_ALPHA_BITS, &alphaBits);

        std::cout
            << "[MENU] Framebuffer alpha bits: "
            << alphaBits
            << std::endl;

        // ImGui initialization
        IMGUI_CHECKVERSION();

        ImGui::CreateContext();

        ImGuiIO& io = ImGui::GetIO();

        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        // Pas de fichier imgui.ini cree dans le dossier du jeu
        io.IniFilename = nullptr;

        ImGui::StyleColorsDark();

        ImGuiStyle& style = ImGui::GetStyle();

        style.WindowRounding = 6.0f;
        style.FrameRounding = 4.0f;
        style.GrabRounding = 4.0f;

        // GLFW backend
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

        // OpenGL backend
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

        // Etat initial : click-through actif, puis visibilite choisie
        SetClickThrough(true);
        SetMenuVisible(kStartVisible);

        std::cout << "[MENU] Initialized successfully." << std::endl;

        return true;
    }

    // =====================================================
    // RENDER
    // =====================================================

    void Render()
    {
        glfwPollEvents();

        HandleInsertKey();

        if (glfwWindowShouldClose(g_window))
        {
            g_stopRequested = true;
            return;
        }

        // Click-through dynamique (souris sur le menu ou non)
        UpdateClickThrough();

        // Quand la fenetre est click-through elle ne recoit plus la position
        // de la souris : on la donne a ImGui nous-memes (survol, drag...)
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

        // Clear with transparent alpha
        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(g_window);
    }

    // =====================================================
    // SHUTDOWN
    // =====================================================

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

        std::cout << "[MENU] Shutdown." << std::endl;
    }
}

// =====================================================
// PUBLIC API
// =====================================================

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

        // Thread qui (re)ecrit les valeurs dans le jeu tres souvent
        std::thread worker(WorkerLoop);

        while (!g_stopRequested)
        {
            Render();
        }

        worker.join();

        Shutdown();

        g_running = false;
    }

    void Stop()
    {
        g_stopRequested = true;
    }
}