#pragma once

// Items 1 a 50. Valeurs reprises du portage de Terraria.Item.SetDefaults (1.4.5.7)
// du wiki : https://terraria.wiki.gg/wiki/Module:Iteminfo/datagen/1

#include <cstdint>

// Les valeurs par defaut sont celles de Item.ResetStats
struct ItemStats
{
    int type = 0;
    int width = 0, height = 0;
    int holdStyle = 0, useStyle = 0;
    int useAnimation = 100, useTime = 100;
    int maxStack = 9999;
    int pick = 0, axe = 0, hammer = 0, tileBoost = 0;
    int createTile = -1, createWall = -1, placeStyle = 0;
    int damage = -1;
    float knockBack = 0.0f;
    int healLife = 0, healMana = 0;
    int alpha = 0;
    float scale = 1.0f;
    int defense = 0;
    int headSlot = -1, bodySlot = -1, legSlot = -1;
    int rare = 0;
    int shoot = 0;
    float shootSpeed = 0.0f;
    int ammo = 0, useAmmo = 0;
    int lifeRegen = 0;
    int value = 0;
    int glowMask = -1;
    int handOnSlot = -1, waistSlot = -1;
    std::uint32_t color = 0; // 0xAABBGGRR
    bool flame = false, noWet = false;
    bool consumable = false, autoReuse = false, useTurn = false;
    bool accessory = false, potion = false, hasVanityEffects = false;
    bool noMelee = false, noUseGraphic = false, notAmmo = false;
    bool melee = false, ranged = false;
};

namespace ItemDB
{
    constexpr int FIRST_ID = 1;
    constexpr int LAST_ID = 50;

    // AmmoID du jeu
    constexpr int AMMO_GEL = 23;
    constexpr int AMMO_ACORN = 27;
    constexpr int AMMO_ARROW = 40;

    inline const char* Name(int id)
    {
        static const char* const names[LAST_ID + 1] =
        {
            "(vide)",
            "Iron Pickaxe", "Dirt Block", "Stone Block", "Iron Broadsword", "Mushroom",
            "Iron Shortsword", "Iron Hammer", "Torch", "Wood", "Iron Axe",
            "Iron Ore", "Copper Ore", "Gold Ore", "Silver Ore", "Copper Watch",
            "Silver Watch", "Gold Watch", "Depth Meter", "Gold Bar", "Copper Bar",
            "Silver Bar", "Iron Bar", "Gel", "Wooden Sword", "Wooden Door",
            "Stone Wall", "Acorn", "Lesser Healing Potion", "Life Crystal", "Dirt Wall",
            "Bottle", "Wooden Table", "Furnace", "Wooden Chair", "Iron Anvil",
            "Work Bench", "Goggles", "Lens", "Wooden Bow", "Wooden Arrow",
            "Flaming Arrow", "Shuriken", "Suspicious Looking Eye", "Demon Bow", "War Axe of the Night",
            "Light's Bane", "Unholy Arrow", "Chest", "Band of Regeneration", "Magic Mirror",
        };

        return (id >= 0 && id <= LAST_ID) ? names[id] : "(hors base)";
    }

    namespace detail
    {
        // Base commune des blocs / meubles poses au sol
        inline void Tile(ItemStats& s, int tile, int w, int h, int value = 0)
        {
            s.useStyle = 1; s.useTurn = true; s.useAnimation = 15; s.useTime = 10;
            s.autoReuse = true; s.consumable = true;
            s.createTile = tile; s.width = w; s.height = h; s.value = value;
        }

        inline void Wall(ItemStats& s, int wall)
        {
            s.useStyle = 1; s.useTurn = true; s.useAnimation = 15; s.useTime = 7;
            s.autoReuse = true; s.consumable = true;
            s.createWall = wall; s.width = 12; s.height = 12;
        }

        // Armes et outils de melee (non empilables)
        inline void Melee(ItemStats& s, int damage, float kb, int anim, int time, int value)
        {
            s.useStyle = 1; s.useAnimation = anim; s.useTime = time;
            s.width = 24; s.height = 28;
            s.damage = damage; s.knockBack = kb; s.value = value;
            s.melee = true; s.maxStack = 1;
        }

        inline void Arrow(ItemStats& s, int projectile, float speed, int damage, float kb, int value)
        {
            s.shoot = projectile; s.shootSpeed = speed; s.damage = damage; s.knockBack = kb;
            s.width = 10; s.height = 28; s.value = value;
            s.consumable = true; s.ammo = AMMO_ARROW; s.ranged = true;
        }

        inline void Bow(ItemStats& s, int damage, float speed, int time, int value)
        {
            s.useStyle = 5; s.useAnimation = time; s.useTime = time;
            s.width = 12; s.height = 28;
            s.shoot = 1; s.useAmmo = AMMO_ARROW; s.shootSpeed = speed; s.damage = damage;
            s.noMelee = true; s.ranged = true; s.value = value; s.maxStack = 1;
        }

        inline void InfoAccessory(ItemStats& s, int h, int value)
        {
            s.width = 24; s.height = h; s.value = value;
            s.accessory = true; s.hasVanityEffects = true; s.maxStack = 1;
        }
    }

    // Retourne false si l'ID n'est pas dans la base
    inline bool Get(int id, ItemStats& s)
    {
        using namespace detail;

        if (id < FIRST_ID || id > LAST_ID)
            return false;

        s = ItemStats{};
        s.type = id;

        switch (id)
        {
        case 1:  Melee(s, 5, 2.0f, 20, 13, 2000); s.pick = 40; s.useTurn = true; s.autoReuse = true; break;
        case 2:  Tile(s, 0, 12, 12); break;
        case 3:  Tile(s, 1, 12, 12); break;
        case 4:  Melee(s, 12, 5.5f, 20, 20, 1800); break;
        case 5:
            s.useStyle = 2; s.useAnimation = 17; s.useTime = 17; s.width = 16; s.height = 18;
            s.healLife = 15; s.consumable = true; s.potion = true; s.value = 1250;
            break;
        case 6:
            Melee(s, 8, 4.0f, 12, 12, 1400);
            s.useStyle = 13; s.width = 50; s.height = 18; s.shoot = 940; s.shootSpeed = 2.1f;
            s.noMelee = true; s.noUseGraphic = true;
            break;
        case 7:  Melee(s, 7, 5.5f, 30, 20, 1600); s.hammer = 40; s.useTurn = true; s.autoReuse = true; break;
        case 8:
            Tile(s, 4, 10, 12, 50);
            s.flame = true; s.noWet = true; s.holdStyle = 1;
            break;
        case 9:  Tile(s, 30, 8, 10); break;
        case 10: Melee(s, 5, 4.5f, 27, 19, 1600); s.axe = 9; s.useTurn = true; s.autoReuse = true; break;
        case 11: Tile(s, 6, 12, 12, 500); break;
        case 12: Tile(s, 7, 12, 12, 250); break;
        case 13: Tile(s, 8, 12, 12, 1500); break;
        case 14: Tile(s, 9, 12, 12, 750); break;
        case 15: InfoAccessory(s, 28, 1000); s.waistSlot = 2; break;
        case 16: InfoAccessory(s, 28, 5000); s.waistSlot = 7; break;
        case 17: InfoAccessory(s, 28, 10000); s.waistSlot = 3; s.rare = 1; break;
        case 18: InfoAccessory(s, 18, 12500); s.rare = 1; break;
        case 19: Tile(s, 239, 20, 20, 6000); s.placeStyle = 6; break;
        case 20: Tile(s, 239, 20, 20, 750); s.placeStyle = 0; break;
        case 21: Tile(s, 239, 20, 20, 3000); s.placeStyle = 4; break;
        case 22: Tile(s, 239, 20, 20, 1500); s.placeStyle = 2; s.color = 0x6E8291A0u; break;
        case 23:
            s.width = 10; s.height = 12; s.alpha = 175; s.ammo = AMMO_GEL;
            s.color = 0x64FF5000u; s.value = 5; s.consumable = true;
            break;
        case 24: Melee(s, 7, 5.0f, 20, 20, 100); break;
        case 25: Tile(s, 10, 14, 28, 200); s.autoReuse = false; break;
        case 26: Wall(s, 1); break;
        case 27: Tile(s, 20, 18, 18, 10); s.ammo = AMMO_ACORN; s.notAmmo = true; break;
        case 28:
            s.useStyle = 9; s.useTurn = true; s.useAnimation = 17; s.useTime = 17;
            s.width = 14; s.height = 24; s.healLife = 50;
            s.consumable = true; s.potion = true; s.value = 300;
            break;
        case 29:
            s.useStyle = 4; s.useAnimation = 30; s.useTime = 30; s.width = 18; s.height = 18;
            s.consumable = true; s.rare = 2; s.value = 75000;
            break;
        case 30: Wall(s, 16); break;
        case 31: Tile(s, 13, 16, 24, 20); break;
        case 32: Tile(s, 14, 26, 20, 300); break;
        case 33: Tile(s, 17, 26, 24, 300); break;
        case 34: Tile(s, 15, 12, 30, 150); break;
        case 35: Tile(s, 16, 28, 14, 5000); break;
        case 36: Tile(s, 18, 28, 14, 150); break;
        case 37: s.width = 28; s.height = 12; s.defense = 1; s.headSlot = 10; s.value = 1000; s.maxStack = 1; break;
        case 38: s.width = 12; s.height = 20; s.value = 500; break;
        case 39: Bow(s, 4, 6.1f, 30, 100); break;
        case 40: Arrow(s, 1, 3.0f, 5, 2.0f, 5); break;
        case 41: Arrow(s, 2, 3.5f, 7, 2.0f, 10); break;
        case 42:
            s.useStyle = 1; s.useAnimation = 15; s.useTime = 15; s.width = 18; s.height = 20;
            s.shoot = 3; s.shootSpeed = 9.0f; s.damage = 10; s.value = 15;
            s.consumable = true; s.noUseGraphic = true; s.noMelee = true; s.ranged = true;
            break;
        case 43:
            s.useStyle = 4; s.useAnimation = 45; s.useTime = 45; s.width = 22; s.height = 14;
            s.consumable = true; s.rare = 1;
            break;
        case 44: Bow(s, 14, 6.7f, 25, 18000); s.knockBack = 1.0f; s.alpha = 30; s.rare = 1; break;
        case 45: Melee(s, 20, 6.0f, 30, 15, 13500); s.axe = 15; s.autoReuse = true; s.rare = 1; break;
        case 46: Melee(s, 16, 5.0f, 20, 20, 13500); s.rare = 1; s.shoot = 974; s.glowMask = 328; break;
        case 47: Arrow(s, 4, 3.4f, 12, 3.0f, 40); s.alpha = 30; s.rare = 1; break;
        case 48: Tile(s, 21, 26, 22, 500); break;
        case 49:
            s.width = 22; s.height = 22; s.accessory = true; s.lifeRegen = 2;
            s.rare = 1; s.value = 50000; s.handOnSlot = 2; s.maxStack = 1;
            break;
        case 50:
            s.useStyle = 4; s.useTurn = true; s.useAnimation = 90; s.useTime = 90;
            s.width = 20; s.height = 20; s.rare = 1; s.value = 50000; s.maxStack = 1;
            break;
        }

        return true;
    }
}