#pragma once

#include <cstdint>
#include "../type.hpp"

class Player {
public:
	static constexpr uintptr_t POS_X = 0x0020;
	static constexpr uintptr_t POS_Y = 0x0024;

	static constexpr uintptr_t WIDTH = 0x0010;
	static constexpr uintptr_t HEIGHT = 0x0014;

	static constexpr uintptr_t STAT_DEFENSE = 0x0420;
	static constexpr uintptr_t STAT_LIFE_MAX = 0x0424;
	static constexpr uintptr_t STAT_LIFE_MAX2 = 0x0428;
	static constexpr uintptr_t STAT_LIFE = 0x042C;
	static constexpr uintptr_t STAT_MANA = 0x0430;
	static constexpr uintptr_t STAT_MANA_MAX = 0x0434;
	static constexpr uintptr_t STAT_MANA_MAX2 = 0x0438;
	static constexpr uintptr_t LIFE_REGEN = 0x043C;
	static constexpr uintptr_t MANA_REGEN = 0x0448;
	static constexpr uintptr_t MELEE_CRIT = 0x0488;
	static constexpr uintptr_t MAGIC_CRIT = 0x048C;
	static constexpr uintptr_t RANGED_CRIT = 0x0490;

	static constexpr uintptr_t GHOST = 0x0740;

	static constexpr uintptr_t BUFF_TYPE = 0x00C8;
	static constexpr uintptr_t BUFF_TIME = 0x00CC;

	static constexpr uintptr_t INVENTORY = 0x00D8;

	static constexpr uintptr_t ARRAY_LENGTH = 0x04;
	static constexpr uintptr_t ARRAY_DATA = 0x08;
	static constexpr int BUFF_SLOTS = 44;
	static constexpr int INVENTORY_SLOTS = 50;

private:
	uintptr_t base() const { return reinterpret_cast<uintptr_t>(this); }

	template <typename T>
	T read(uintptr_t offset) const {
		return *reinterpret_cast<const T*>(base() + offset);
	}

	template <typename T>
	void write(uintptr_t offset, T value) {
		*reinterpret_cast<T*>(base() + offset) = value;
	}

#define PLAYER_PROP(Type, name, offset)                                  \
	Type get_##name() const { return read<Type>(offset); }               \
	void set_##name(Type value) { write<Type>(offset, value); }

public:
	PLAYER_PROP(float, posX, POS_X)
		PLAYER_PROP(float, posY, POS_Y)

		Vector2 get_position() const { return read<Vector2>(POS_X); }
	void set_position(Vector2 value) { write<Vector2>(POS_X, value); }

	PLAYER_PROP(int, width, WIDTH)
		PLAYER_PROP(int, height, HEIGHT)

		PLAYER_PROP(int, statDefense, STAT_DEFENSE)
		PLAYER_PROP(int, statLifeMax, STAT_LIFE_MAX)
		PLAYER_PROP(int, statLifeMax2, STAT_LIFE_MAX2)
		PLAYER_PROP(int, statLife, STAT_LIFE)
		PLAYER_PROP(int, statMana, STAT_MANA)
		PLAYER_PROP(int, statManaMax, STAT_MANA_MAX)
		PLAYER_PROP(int, statManaMax2, STAT_MANA_MAX2)
		PLAYER_PROP(int, lifeRegen, LIFE_REGEN)
		PLAYER_PROP(int, manaRegen, MANA_REGEN)
		PLAYER_PROP(int, meleeCrit, MELEE_CRIT)
		PLAYER_PROP(int, magicCrit, MAGIC_CRIT)
		PLAYER_PROP(int, rangedCrit, RANGED_CRIT)

		PLAYER_PROP(bool, ghost, GHOST)

		uintptr_t get_buffTypeArray() const { return read<uintptr_t>(BUFF_TYPE); }
	uintptr_t get_buffTimeArray() const { return read<uintptr_t>(BUFF_TIME); }
	uintptr_t get_inventoryArray() const { return read<uintptr_t>(INVENTORY); }
};

#undef PLAYER_PROP