#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "item_database.hpp"

// Offsets de Terraria.Item (structure Cheat Engine)
class Item {
public:
    static constexpr std::uintptr_t WIDTH = 0x018;
    static constexpr std::uintptr_t HEIGHT = 0x01C;
    static constexpr std::uintptr_t SHADOW_ORB_PRICE = 0x020;
    static constexpr std::uintptr_t DUNGEON_PRICE = 0x024;
    static constexpr std::uintptr_t QUEEN_BEE_PRICE = 0x028;
    static constexpr std::uintptr_t HELL_PRICE = 0x02C;
    static constexpr std::uintptr_t ECLIPSE_PRICE = 0x030;
    static constexpr std::uintptr_t ECLIPSE_POST_PLANTERA_PRICE = 0x034;
    static constexpr std::uintptr_t ECLIPSE_MOTHRON_PRICE = 0x038;
    static constexpr std::uintptr_t TILE_WAND = 0x03C;
    static constexpr std::uintptr_t TOOLTIP_CONTEXT = 0x040;
    static constexpr std::uintptr_t TOOLTIP_SLOT = 0x044;
    static constexpr std::uintptr_t FISHING_POLE = 0x048;
    static constexpr std::uintptr_t BAIT = 0x04C;
    static constexpr std::uintptr_t TYPE = 0x050;
    static constexpr std::uintptr_t HOLD_STYLE = 0x054;
    static constexpr std::uintptr_t USE_STYLE = 0x058;
    static constexpr std::uintptr_t USE_ANIMATION = 0x05C;
    static constexpr std::uintptr_t USE_TIME = 0x060;
    static constexpr std::uintptr_t STACK = 0x064;
    static constexpr std::uintptr_t MAX_STACK = 0x068;
    static constexpr std::uintptr_t PICK = 0x06C;
    static constexpr std::uintptr_t AXE = 0x070;
    static constexpr std::uintptr_t HAMMER = 0x074;
    static constexpr std::uintptr_t TILE_BOOST = 0x078;
    static constexpr std::uintptr_t CREATE_TILE = 0x07C;
    static constexpr std::uintptr_t CREATE_WALL = 0x080;
    static constexpr std::uintptr_t PLACE_STYLE = 0x084;
    static constexpr std::uintptr_t DAMAGE = 0x088;
    static constexpr std::uintptr_t KNOCK_BACK = 0x08C;
    static constexpr std::uintptr_t HEAL_LIFE = 0x090;
    static constexpr std::uintptr_t HEAL_MANA = 0x094;
    static constexpr std::uintptr_t ALPHA = 0x098;
    static constexpr std::uintptr_t SCALE = 0x09C;
    static constexpr std::uintptr_t USE_SOUND_PITCH = 0x0A0;
    static constexpr std::uintptr_t DEFENSE = 0x0A4;
    static constexpr std::uintptr_t HEAD_SLOT = 0x0A8;
    static constexpr std::uintptr_t BODY_SLOT = 0x0AC;
    static constexpr std::uintptr_t LEG_SLOT = 0x0B0;
    static constexpr std::uintptr_t STRING_COLOR = 0x0B4;
    static constexpr std::uintptr_t RARE = 0x0B8;
    static constexpr std::uintptr_t SHOOT = 0x0BC;
    static constexpr std::uintptr_t SHOOT_SPEED = 0x0C0;
    static constexpr std::uintptr_t AMMO = 0x0C4;
    static constexpr std::uintptr_t USE_AMMO = 0x0C8;
    static constexpr std::uintptr_t LIFE_REGEN = 0x0CC;
    static constexpr std::uintptr_t MANA_INCREASE = 0x0D0;
    static constexpr std::uintptr_t MANA = 0x0D4;
    static constexpr std::uintptr_t VALUE = 0x0D8;
    static constexpr std::uintptr_t BUFF_TYPE = 0x0DC;
    static constexpr std::uintptr_t BUFF_TIME = 0x0E0;
    static constexpr std::uintptr_t MOUNT_TYPE = 0x0E4;
    static constexpr std::uintptr_t SHOP_SPECIAL_CURRENCY = 0x0E8;
    static constexpr std::uintptr_t CRIT = 0x0EC;
    static constexpr std::uintptr_t ARMOR_PENETRATION = 0x0F0;
    static constexpr std::uintptr_t BONUS_TAG_DAMAGE = 0x0F4;
    static constexpr std::uintptr_t REUSE_DELAY = 0x0F8;
    static constexpr std::uintptr_t MAKE_NPC = 0x0FC;
    static constexpr std::uintptr_t HAIR_DYE = 0x0FE;
    static constexpr std::uintptr_t GLOW_MASK = 0x100;
    static constexpr std::uintptr_t QUEST_ITEM = 0x102;
    static constexpr std::uintptr_t FLAME = 0x103;
    static constexpr std::uintptr_t MECH = 0x104;
    static constexpr std::uintptr_t WORN_ARMOR = 0x105;
    static constexpr std::uintptr_t DYE = 0x106;
    static constexpr std::uintptr_t EXPERT_ONLY = 0x107;
    static constexpr std::uintptr_t EXPERT = 0x108;
    static constexpr std::uintptr_t IS_ASHOP_ITEM = 0x109;
    static constexpr std::uintptr_t PAINT = 0x10A;
    static constexpr std::uintptr_t PAINT_COATING = 0x10B;
    static constexpr std::uintptr_t FAVORITED = 0x10C;
    static constexpr std::uintptr_t CHANNEL = 0x10D;
    static constexpr std::uintptr_t ACCESSORY = 0x10E;
    static constexpr std::uintptr_t POTION = 0x10F;
    static constexpr std::uintptr_t CONSUMABLE = 0x110;
    static constexpr std::uintptr_t AUTO_REUSE = 0x111;
    static constexpr std::uintptr_t USE_TURN = 0x112;
    static constexpr std::uintptr_t HAND_ON_SLOT = 0x113;
    static constexpr std::uintptr_t HAND_OFF_SLOT = 0x114;
    static constexpr std::uintptr_t BACK_SLOT = 0x115;
    static constexpr std::uintptr_t FRONT_SLOT = 0x116;
    static constexpr std::uintptr_t SHOE_SLOT = 0x117;
    static constexpr std::uintptr_t WAIST_SLOT = 0x118;
    static constexpr std::uintptr_t WING_SLOT = 0x119;
    static constexpr std::uintptr_t SHIELD_SLOT = 0x11A;
    static constexpr std::uintptr_t NECK_SLOT = 0x11B;
    static constexpr std::uintptr_t FACE_SLOT = 0x11C;
    static constexpr std::uintptr_t BALLOON_SLOT = 0x11D;
    static constexpr std::uintptr_t BEARD_SLOT = 0x11E;
    static constexpr std::uintptr_t VOICE_SLOT = 0x11F;
    static constexpr std::uintptr_t NOT_AMMO = 0x120;
    static constexpr std::uintptr_t BUY_ONCE = 0x121;
    static constexpr std::uintptr_t NO_USE_GRAPHIC = 0x122;
    static constexpr std::uintptr_t NO_MELEE = 0x123;
    static constexpr std::uintptr_t BUY = 0x124;
    static constexpr std::uintptr_t SOCIAL = 0x125;
    static constexpr std::uintptr_t VANITY = 0x126;
    static constexpr std::uintptr_t MATERIAL = 0x127;
    static constexpr std::uintptr_t NO_WET = 0x128;
    static constexpr std::uintptr_t CART_TRACK = 0x129;
    static constexpr std::uintptr_t UNIQUE_STACK = 0x12A;
    static constexpr std::uintptr_t SHOOTS_EVERY_USE = 0x12B;
    static constexpr std::uintptr_t CHLOROPHYTE_EXTRACTINATOR_CONSUMABLE = 0x12C;
    static constexpr std::uintptr_t DD2_SUMMON = 0x12D;
    static constexpr std::uintptr_t PREFIX = 0x12E;
    static constexpr std::uintptr_t MELEE = 0x12F;
    static constexpr std::uintptr_t MAGIC = 0x130;
    static constexpr std::uintptr_t RANGED = 0x131;
    static constexpr std::uintptr_t SUMMON = 0x132;
    static constexpr std::uintptr_t SENTRY = 0x133;
    static constexpr std::uintptr_t NEW_AND_SHINY = 0x134;
    static constexpr std::uintptr_t HAS_VANITY_EFFECTS = 0x135;
    static constexpr std::uintptr_t COLOR = 0x138;
    static constexpr std::uintptr_t SHOP_CUSTOM_PRICE = 0x13C;
    static constexpr std::uintptr_t SHOP_CUSTOM_PRICE_2 = 0x140;
    static constexpr std::uintptr_t SHOP_CUSTOM_PRICE_3 = 0x144;
    static constexpr std::uintptr_t SHOP_CUSTOM_PRICE_4 = 0x148;

    // On ne modifie que [FIELDS_BEGIN, FIELDS_END[ : avant, il y a le
    // method table et des references .NET qu'il ne faut pas ecraser
    static constexpr std::uintptr_t FIELDS_BEGIN = WIDTH;
    static constexpr std::uintptr_t FIELDS_END = COLOR + 4;
    static constexpr std::size_t FIELDS_SIZE = FIELDS_END - FIELDS_BEGIN;

    // img : copie locale de [FIELDS_BEGIN, FIELDS_END[
    // Equivalent de SetDefaults : on reecrit tous les champs, pas seulement type.
    // Conserves : constantes de prix, favorited, shopCustomPrice.
    // type est mis a 0 ici ; l'appelant l'ecrit en dernier.
    static void Apply(std::uint8_t* img, const ItemStats& s, int stack)
    {
        Put(img, TYPE, 0);
        Put(img, STACK, stack);

        Put(img, WIDTH, s.width);
        Put(img, HEIGHT, s.height);
        Put(img, HOLD_STYLE, s.holdStyle);
        Put(img, USE_STYLE, s.useStyle);
        Put(img, USE_ANIMATION, s.useAnimation);
        Put(img, USE_TIME, s.useTime);
        Put(img, MAX_STACK, s.maxStack);
        Put(img, PICK, s.pick);
        Put(img, AXE, s.axe);
        Put(img, HAMMER, s.hammer);
        Put(img, TILE_BOOST, s.tileBoost);
        Put(img, CREATE_TILE, s.createTile);
        Put(img, CREATE_WALL, s.createWall);
        Put(img, PLACE_STYLE, s.placeStyle);
        Put(img, DAMAGE, s.damage);
        Put(img, KNOCK_BACK, s.knockBack);
        Put(img, HEAL_LIFE, s.healLife);
        Put(img, HEAL_MANA, s.healMana);
        Put(img, ALPHA, s.alpha);
        Put(img, SCALE, s.scale);
        Put(img, DEFENSE, s.defense);
        Put(img, HEAD_SLOT, s.headSlot);
        Put(img, BODY_SLOT, s.bodySlot);
        Put(img, LEG_SLOT, s.legSlot);
        Put(img, RARE, s.rare);
        Put(img, SHOOT, s.shoot);
        Put(img, SHOOT_SPEED, s.shootSpeed);
        Put(img, AMMO, s.ammo);
        Put(img, USE_AMMO, s.useAmmo);
        Put(img, LIFE_REGEN, s.lifeRegen);
        Put(img, VALUE, s.value);
        Put(img, COLOR, s.color);

        Put(img, GLOW_MASK, static_cast<std::int16_t>(s.glowMask));
        Put(img, HAND_ON_SLOT, static_cast<std::int8_t>(s.handOnSlot));
        Put(img, WAIST_SLOT, static_cast<std::int8_t>(s.waistSlot));

        Put(img, FLAME, s.flame);
        Put(img, NO_WET, s.noWet);
        Put(img, CONSUMABLE, s.consumable);
        Put(img, AUTO_REUSE, s.autoReuse);
        Put(img, USE_TURN, s.useTurn);
        Put(img, ACCESSORY, s.accessory);
        Put(img, POTION, s.potion);
        Put(img, HAS_VANITY_EFFECTS, s.hasVanityEffects);
        Put(img, NO_MELEE, s.noMelee);
        Put(img, NO_USE_GRAPHIC, s.noUseGraphic);
        Put(img, NOT_AMMO, s.notAmmo);
        Put(img, MELEE, s.melee);
        Put(img, RANGED, s.ranged);

        // Champs non utilises par les items 1-50 : effacer les restes de l'ancien item
        Put(img, TILE_WAND, -1);
        Put(img, TOOLTIP_CONTEXT, -1);
        Put(img, FISHING_POLE, 0);
        Put(img, BAIT, 0);
        Put(img, USE_SOUND_PITCH, 0);
        Put(img, STRING_COLOR, 0);
        Put(img, BUFF_TYPE, 0);
        Put(img, BUFF_TIME, 0);
        Put(img, MOUNT_TYPE, -1);
        Put(img, SHOP_SPECIAL_CURRENCY, -1);
        Put(img, MANA_INCREASE, 0);
        Put(img, MANA, 0);
        Put(img, CRIT, 0);
        Put(img, ARMOR_PENETRATION, 0);
        Put(img, BONUS_TAG_DAMAGE, 0);
        Put(img, REUSE_DELAY, 0);
        Put(img, MAKE_NPC, std::int16_t{ 0 });
        Put(img, HAIR_DYE, std::int16_t{ -1 });
        Put(img, HAND_OFF_SLOT, std::int8_t{ -1 });
        Put(img, BACK_SLOT, std::int8_t{ -1 });
        Put(img, FRONT_SLOT, std::int8_t{ -1 });
        Put(img, SHOE_SLOT, std::int8_t{ -1 });
        Put(img, WING_SLOT, std::int8_t{ -1 });
        Put(img, SHIELD_SLOT, std::int8_t{ -1 });
        Put(img, NECK_SLOT, std::int8_t{ -1 });
        Put(img, FACE_SLOT, std::int8_t{ -1 });
        Put(img, BALLOON_SLOT, std::int8_t{ -1 });
        Put(img, BEARD_SLOT, std::int8_t{ -1 });
        Put(img, VOICE_SLOT, std::uint8_t{ 0 });
        Put(img, QUEST_ITEM, std::uint8_t{ 0 });
        Put(img, MECH, std::uint8_t{ 0 });
        Put(img, WORN_ARMOR, std::uint8_t{ 0 });
        Put(img, DYE, std::uint8_t{ 0 });
        Put(img, EXPERT_ONLY, std::uint8_t{ 0 });
        Put(img, EXPERT, std::uint8_t{ 0 });
        Put(img, IS_ASHOP_ITEM, std::uint8_t{ 0 });
        Put(img, PAINT, std::uint8_t{ 0 });
        Put(img, PAINT_COATING, std::uint8_t{ 0 });
        Put(img, CHANNEL, std::uint8_t{ 0 });
        Put(img, BUY_ONCE, std::uint8_t{ 0 });
        Put(img, BUY, std::uint8_t{ 0 });
        Put(img, SOCIAL, std::uint8_t{ 0 });
        Put(img, VANITY, std::uint8_t{ 0 });
        Put(img, MATERIAL, std::uint8_t{ 0 });
        Put(img, CART_TRACK, std::uint8_t{ 0 });
        Put(img, UNIQUE_STACK, std::uint8_t{ 0 });
        Put(img, SHOOTS_EVERY_USE, std::uint8_t{ 0 });
        Put(img, CHLOROPHYTE_EXTRACTINATOR_CONSUMABLE, std::uint8_t{ 0 });
        Put(img, DD2_SUMMON, std::uint8_t{ 0 });
        Put(img, PREFIX, std::uint8_t{ 0 });
        Put(img, MAGIC, std::uint8_t{ 0 });
        Put(img, SUMMON, std::uint8_t{ 0 });
        Put(img, SENTRY, std::uint8_t{ 0 });
        Put(img, NEW_AND_SHINY, std::uint8_t{ 0 });
    }

private:
    template <typename T>
    static void Put(std::uint8_t* img, std::uintptr_t offset, T value)
    {
        std::memcpy(img + (offset - FIELDS_BEGIN), &value, sizeof(T));
    }
};