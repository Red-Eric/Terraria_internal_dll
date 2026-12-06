#pragma once

#include <cstdint>
#include "../type.hpp"


class Player {
public:

	// ==================== OFFSETS : POSITION (float) ====================
	static constexpr uintptr_t POS_X = 0x0020; // Position X du joueur
	static constexpr uintptr_t POS_Y = 0x0024; // Position Y du joueur (POS_X + 4 : les deux forment un Vector2)

	// ==================== OFFSETS : STATISTIQUES (int) ====================
	static constexpr uintptr_t STAT_DEFENSE = 0x0420; // Défense totale du joueur
	static constexpr uintptr_t STAT_LIFE_MAX = 0x0424; // Points de vie maximum de base
	static constexpr uintptr_t STAT_LIFE_MAX2 = 0x0428; // Points de vie maximum finaux (après bonus)
	static constexpr uintptr_t STAT_LIFE = 0x042C; // Points de vie actuels
	static constexpr uintptr_t STAT_MANA = 0x0430; // Mana actuel
	static constexpr uintptr_t STAT_MANA_MAX = 0x0434; // Mana maximum de base
	static constexpr uintptr_t STAT_MANA_MAX2 = 0x0438; // Mana maximum final (après bonus)
	static constexpr uintptr_t LIFE_REGEN = 0x043C; // Vitesse de régénération de vie
	static constexpr uintptr_t MANA_REGEN = 0x0448; // Vitesse de régénération de mana
	static constexpr uintptr_t MELEE_CRIT = 0x0488; // % de coups critiques au corps à corps
	static constexpr uintptr_t MAGIC_CRIT = 0x048C; // % de coups critiques magiques
	static constexpr uintptr_t RANGED_CRIT = 0x0490; // % de coups critiques à distance

	// ==================== OFFSETS : MISC (bool) ====================
	static constexpr uintptr_t GHOST = 0x0740; // Mode fantôme

	// ==================== OFFSETS : BUFFS (tableaux .NET int[]) ====================
	// Ces deux champs sont des POINTEURS vers un tableau d'entiers :
	//   buffType = *(Player + 0xC8) -> int[44] : ID du buff de chaque slot (0 = slot libre)
	//   buffTime = *(Player + 0xCC) -> int[44] : durée restante en ticks (60 = 1 seconde)
	static constexpr uintptr_t BUFF_TYPE = 0x00C8; // Pointeur vers int[] buffType
	static constexpr uintptr_t BUFF_TIME = 0x00CC; // Pointeur vers int[] buffTime

	// Disposition d'un tableau .NET (x86) :
	//   +0x00 : MethodTable
	//   +0x04 : longueur du tableau (44 pour les buffs)
	//   +0x08 : premier élément (élément i = +0x08 + i * 4, dernier = +0xB4)
	static constexpr uintptr_t ARRAY_LENGTH = 0x04; // Longueur du tableau
	static constexpr uintptr_t ARRAY_DATA = 0x08; // Premier élément
	static constexpr int BUFF_SLOTS = 44;         // Nombre de slots de buffs

private:
	// ------------------------------------------------------------------------
	//  Accès mémoire de base (this est converti en adresse d'octets)
	// ------------------------------------------------------------------------
	uintptr_t base() const { return reinterpret_cast<uintptr_t>(this); }

	template <typename T>
	T read(uintptr_t offset) const {
		return *reinterpret_cast<const T*>(base() + offset);
	}

	template <typename T>
	void write(uintptr_t offset, T value) {
		*reinterpret_cast<T*>(base() + offset) = value;
	}

	// Génère get_<name>() et set_<name>() pour un offset donné
#define PLAYER_PROP(Type, name, offset)                                  \
	Type get_##name() const { return read<Type>(offset); }               \
	void set_##name(Type value) { write<Type>(offset, value); }

public:

	// ==================== POSITION ====================
	PLAYER_PROP(float, posX, POS_X)
		PLAYER_PROP(float, posY, POS_Y)

		Vector2 get_position() const { return read<Vector2>(POS_X); }
	void set_position(Vector2 value) { write<Vector2>(POS_X, value); }

	// ==================== STATISTIQUES (int) ====================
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

		// ==================== MISC (bool = 1 octet dans Terraria) ====================
		PLAYER_PROP(bool, ghost, GHOST)

		// ==================== BUFFS ====================
		// Pointeurs bruts vers les tableaux (adresse de l'objet int[])
		uintptr_t get_buffTypeArray() const { return read<uintptr_t>(BUFF_TYPE); }
	uintptr_t get_buffTimeArray() const { return read<uintptr_t>(BUFF_TIME); }
};

#undef PLAYER_PROP