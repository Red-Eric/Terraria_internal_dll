#pragma once

#include <cstdint>
#include <iostream>


class Player {
public:

	// ==================== OFFSETS : BUFF ====================
	static constexpr uintptr_t BLACK_BELT = 0x06FF; // Esquive automatique grâce à la ceinture noire
	static constexpr uintptr_t ICE_SKATE = 0x0701; // Patinage sur la glace
	static constexpr uintptr_t CARPET = 0x0702; // Tapis volant équipé
	static constexpr uintptr_t CAN_CARPET = 0x0703; // Peut utiliser le tapis volant
	static constexpr uintptr_t CRIMSON_REGEN = 0x0705; // Régénération de vie liée à la carminite
	static constexpr uintptr_t GHOST_HEAL = 0x0706; // Régénération de vie du mode fantôme
	static constexpr uintptr_t POWER_RUN = 0x070B; // Bonus de course rapide
	static constexpr uintptr_t ICE_BARRIER = 0x070E; // Barrière de glace protectrice
	static constexpr uintptr_t PANIC = 0x0717; // Effet de panique : vitesse augmentée
	static constexpr uintptr_t SHADOW_DODGE = 0x071A; // Esquive de l'ombre (Shadow Dodge)
	static constexpr uintptr_t PALLADIUM_REGEN = 0x071B; // Régénération du palladium
	static constexpr uintptr_t ON_HIT_DODGE = 0x071C; // Esquive déclenchée après un coup
	static constexpr uintptr_t ON_HIT_REGEN = 0x071D; // Régénération déclenchée après un coup
	static constexpr uintptr_t ON_HIT_PETAL = 0x071E; // Pétales générés après avoir reçu un coup
	static constexpr uintptr_t IMMUNE = 0x074D; // Invincibilité temporaire
	static constexpr uintptr_t BONE_ARMOR = 0x0743; // Armure d'os
	static constexpr uintptr_t FROST_ARMOR = 0x0744; // Armure de givre
	static constexpr uintptr_t HONEY = 0x0745; // Effet du miel
	static constexpr uintptr_t CRYSTAL_LEAF = 0x0746; // Feuille de cristal protectrice
	static constexpr uintptr_t MANA_REGEN_BUFF = 0x07BF; // Bonus de régénération de mana
	static constexpr uintptr_t NO_KNOCKBACK = 0x07C0; // Immunité au recul (Knockback)
	static constexpr uintptr_t SPACE_GUN = 0x07C2; // Bonus d'utilisation du pistolet spatial
	static constexpr uintptr_t AMMO_COST_80 = 0x07C5; // 80 % de chances de ne pas consommer de munitions
	static constexpr uintptr_t AMMO_COST_75 = 0x07C6; // 75 % de chances de ne pas consommer de munitions
	static constexpr uintptr_t MAGIC_QUIVER = 0x07C7; // Bonus du carquois magique
	static constexpr uintptr_t MAGMA_STONE = 0x07C8; // Effet de la pierre de magma
	static constexpr uintptr_t LAVA_ROSE = 0x07C9; // Protection liée à la rose de lave
	static constexpr uintptr_t LIGHT_ORB = 0x07ED; // Orbe lumineux actif
	static constexpr uintptr_t MAGIC_CUFFS = 0x0846; // Récupération de mana après avoir reçu des dégâts
	static constexpr uintptr_t COLD_DASH = 0x0847; // Effet de charge glaciale
	static constexpr uintptr_t ARCHERY = 0x0859; // Bonus de dégâts et vitesse des flèches
	static constexpr uintptr_t LONG_INVINCE = 0x0889; // Durée d'invincibilité prolongée
	static constexpr uintptr_t P_STONE = 0x088A; // Effet de la pierre philosophale
	static constexpr uintptr_t MANA_FLOWER = 0x088B; // Utilisation automatique des potions de mana
	static constexpr uintptr_t JUMP_BOOST = 0x08E6; // Bonus de hauteur de saut
	static constexpr uintptr_t NO_FALL_DMG = 0x08E7; // Immunité aux dégâts de chute
	static constexpr uintptr_t LAVA_IMMUNE = 0x08EB; // Immunité à la lave
	static constexpr uintptr_t GILLS = 0x08EC; // Respiration sous l'eau
	static constexpr uintptr_t SLOW_FALL = 0x08ED; // Chute ralentie
	static constexpr uintptr_t FIND_TREASURE = 0x08EE; // Détection des trésors et minerais
	static constexpr uintptr_t INVIS = 0x08F0; // Invisibilité du joueur
	static constexpr uintptr_t DETECT_CREATURE = 0x08F1; // Détection des créatures
	static constexpr uintptr_t NIGHT_VISION = 0x08F2; // Vision nocturne
	static constexpr uintptr_t WATER_WALK = 0x090C; // Marche sur l'eau
	static constexpr uintptr_t GRAV_CONTROL = 0x090E; // Contrôle de la gravité

	// ==================== OFFSETS : GHOST ====================
	static constexpr uintptr_t GHOST = 0x0740; // Mode fantôme

	// ==================== OFFSETS : SUMMON ====================
	static constexpr uintptr_t PYGMY = 0x0727; // Invocation du pygmée
	static constexpr uintptr_t SLIME = 0x0729; // Invocation du slime
	static constexpr uintptr_t BUNNY = 0x07F1; // Invocation du lapin
	static constexpr uintptr_t TURTLE = 0x07F2; // Invocation de la tortue
	static constexpr uintptr_t EATER = 0x07F3; // Invocation du mangeur de mondes
	static constexpr uintptr_t PENGUIN = 0x07F4; // Invocation du pingouin
	static constexpr uintptr_t SNOWMAN = 0x084C; // Invocation du bonhomme de neige
	static constexpr uintptr_t DINO = 0x084E; // Invocation du dinosaure
	static constexpr uintptr_t HORNET = 0x0850; // Invocation du frelon
	static constexpr uintptr_t TIKI = 0x0852; // Invocation du tiki
	static constexpr uintptr_t PARROT = 0x0853; // Invocation du perroquet
	static constexpr uintptr_t TRUFFLE = 0x0854; // Invocation du champignon truffe
	static constexpr uintptr_t SAPLING = 0x0855; // Invocation du jeune arbre
	static constexpr uintptr_t WISP = 0x0857; // Invocation du feu follet
	static constexpr uintptr_t LIZARD = 0x0858; // Invocation du lézard

	// ==================== OFFSETS : MOUVEMENT ET MOBILITÉ ====================
	static constexpr uintptr_t DASH_TYPE = 0x0244; // Type de dash disponible
	static constexpr uintptr_t DASH = 0x0248; // État ou valeur du dash
	static constexpr uintptr_t DASH_TIME = 0x024C; // Durée du dash
	static constexpr uintptr_t TIME_SINCE_LAST_DASH_START = 0x0250; // Temps écoulé depuis le dernier dash
	static constexpr uintptr_t DASH_DELAY = 0x0254; // Délai avant un nouveau dash
	static constexpr uintptr_t EOC_DASH = 0x0258; // Dash de l'Œil de Cthulhu
	static constexpr uintptr_t SPIKED_BOOTS = 0x027C; // Niveau des bottes à crampons
	static constexpr uintptr_t CARPET_FRAME = 0x0280; // Frame d'animation du tapis volant
	static constexpr uintptr_t CARPET_TIME = 0x0288; // Temps d'utilisation du tapis volant
	static constexpr uintptr_t WINGS = 0x02E4; // Type d'ailes équipées
	static constexpr uintptr_t WINGS_LOGIC = 0x02E8; // État logique des ailes
	static constexpr uintptr_t WING_TIME_MAX = 0x02EC; // Temps maximal de vol
	static constexpr uintptr_t WING_FRAME = 0x02F0; // Frame actuelle de l'animation des ailes
	static constexpr uintptr_t WING_FRAME_COUNTER = 0x02F4; // Compteur des frames des ailes
	static constexpr uintptr_t JUMP = 0x03C8; // État ou puissance du saut

	// ==================== OFFSETS : STATISTIQUES ====================
	static constexpr uintptr_t EXTRA_ACCESSORY_SLOTS = 0x01BC; // Emplacements d'accessoires supplémentaires
	static constexpr uintptr_t BEETLE_ORBS = 0x01D4; // Nombre d'orbes du scarabée
	static constexpr uintptr_t SOLAR_SHIELDS = 0x01E0; // Nombre de boucliers solaires
	static constexpr uintptr_t SOLAR_COUNTER = 0x01E4; // Compteur des boucliers solaires
	static constexpr uintptr_t NEBULA_LEVEL_LIFE = 0x01E8; // Niveau du bonus de vie Nébuleuse
	static constexpr uintptr_t NEBULA_LEVEL_MANA = 0x01EC; // Niveau du bonus de mana Nébuleuse
	static constexpr uintptr_t NEBULA_MANA_COUNTER = 0x01F0; // Compteur du bonus de mana Nébuleuse
	static constexpr uintptr_t NEBULA_LEVEL_DAMAGE = 0x01F4; // Niveau du bonus de dégâts Nébuleuse
	static constexpr uintptr_t MANA_REGEN_BONUS = 0x023C; // Bonus de régénération de mana
	static constexpr uintptr_t MAX_MINIONS = 0x02C8; // Nombre maximal de serviteurs invocables
	static constexpr uintptr_t NUM_MINIONS = 0x02CC; // Nombre actuel de serviteurs
	static constexpr uintptr_t STAT_DEFENSE = 0x0420; // Défense totale du joueur
	static constexpr uintptr_t STAT_LIFE_MAX = 0x0424; // Points de vie maximum de base
	static constexpr uintptr_t STAT_LIFE_MAX2 = 0x0428; // Points de vie maximum après bonus (500)
	static constexpr uintptr_t STAT_LIFE = 0x042C; // Points de vie actuels
	static constexpr uintptr_t STAT_MANA = 0x0430; // Mana actuel
	static constexpr uintptr_t STAT_MANA_MAX = 0x0434; // Mana maximum de base (500)
	static constexpr uintptr_t STAT_MANA_MAX2 = 0x0438; // Mana maximum après bonus
	static constexpr uintptr_t LIFE_REGEN = 0x043C; // Vitesse de régénération de vie
	static constexpr uintptr_t LIFE_REGEN_COUNT = 0x0440; // Compteur interne de régénération de vie
	static constexpr uintptr_t MANA_REGEN = 0x0448; // Vitesse de régénération de mana
	static constexpr uintptr_t MANA_REGEN_COUNT = 0x044C; // Compteur interne de régénération de mana
	static constexpr uintptr_t MELEE_CRIT = 0x0488; // % de coups critiques au corps à corps
	static constexpr uintptr_t MAGIC_CRIT = 0x048C; // % de coups critiques magiques
	static constexpr uintptr_t RANGED_CRIT = 0x0490; // % de coups critiques à distance

private:
	// ------------------------------------------------------------------------
	//  Accès mémoire de base (this est converti en adresse d'octets)
	// ------------------------------------------------------------------------
	uintptr_t base() const { return reinterpret_cast<uintptr_t>(this); }

	template <typename T>
	T read(uintptr_t offset) const {
		if (!this) return T{};
		return *reinterpret_cast<T*>(base() + offset);
	}

	template <typename T>
	void write(uintptr_t offset, T value) {
		if (!this) return;
		*reinterpret_cast<T*>(base() + offset) = value;
	}

	// Génère get_<name>() et set_<name>() pour un offset donné
#define PLAYER_PROP(Type, name, offset)                                  \
	Type get_##name() const { return read<Type>(offset); }               \
	void set_##name(Type value) { write<Type>(offset, value); }

public:

	// ==================== BUFF ====================
	PLAYER_PROP(int, blackBelt, BLACK_BELT)
		PLAYER_PROP(int, iceSkate, ICE_SKATE)
		PLAYER_PROP(int, carpet, CARPET)
		PLAYER_PROP(int, canCarpet, CAN_CARPET)
		PLAYER_PROP(int, crimsonRegen, CRIMSON_REGEN)
		PLAYER_PROP(int, ghostHeal, GHOST_HEAL)
		PLAYER_PROP(int, powerrun, POWER_RUN)
		PLAYER_PROP(int, iceBarrier, ICE_BARRIER)
		PLAYER_PROP(int, panic, PANIC)
		PLAYER_PROP(int, shadowDodge, SHADOW_DODGE)
		PLAYER_PROP(int, palladiumRegen, PALLADIUM_REGEN)
		PLAYER_PROP(int, onHitDodge, ON_HIT_DODGE)
		PLAYER_PROP(int, onHitRegen, ON_HIT_REGEN)
		PLAYER_PROP(int, onHitPetal, ON_HIT_PETAL)
		PLAYER_PROP(int, immune, IMMUNE)
		PLAYER_PROP(int, boneArmor, BONE_ARMOR)
		PLAYER_PROP(int, frostArmor, FROST_ARMOR)
		PLAYER_PROP(int, honey, HONEY)
		PLAYER_PROP(int, crystalLeaf, CRYSTAL_LEAF)
		PLAYER_PROP(int, manaRegenBuff, MANA_REGEN_BUFF)
		PLAYER_PROP(int, noKnockback, NO_KNOCKBACK)
		PLAYER_PROP(int, spaceGun, SPACE_GUN)
		PLAYER_PROP(int, ammoCost80, AMMO_COST_80)
		PLAYER_PROP(int, ammoCost75, AMMO_COST_75)
		PLAYER_PROP(int, magicQuiver, MAGIC_QUIVER)
		PLAYER_PROP(int, magmaStone, MAGMA_STONE)
		PLAYER_PROP(int, lavaRose, LAVA_ROSE)
		PLAYER_PROP(int, lightOrb, LIGHT_ORB)
		PLAYER_PROP(int, magicCuffs, MAGIC_CUFFS)
		PLAYER_PROP(int, coldDash, COLD_DASH)
		PLAYER_PROP(int, archery, ARCHERY)
		PLAYER_PROP(int, longInvince, LONG_INVINCE)
		PLAYER_PROP(int, pStone, P_STONE)
		PLAYER_PROP(int, manaFlower, MANA_FLOWER)
		PLAYER_PROP(int, jumpBoost, JUMP_BOOST)
		PLAYER_PROP(int, noFallDmg, NO_FALL_DMG)
		PLAYER_PROP(int, lavaImmune, LAVA_IMMUNE)
		PLAYER_PROP(int, gills, GILLS)
		PLAYER_PROP(int, slowFall, SLOW_FALL)
		PLAYER_PROP(int, findTreasure, FIND_TREASURE)
		PLAYER_PROP(int, invis, INVIS)
		PLAYER_PROP(int, detectCreature, DETECT_CREATURE)
		PLAYER_PROP(int, nightVision, NIGHT_VISION)
		PLAYER_PROP(int, waterWalk, WATER_WALK)
		PLAYER_PROP(int, gravControl, GRAV_CONTROL)

		// ==================== GHOST ====================
		PLAYER_PROP(int, ghost, GHOST)

		// ==================== SUMMON ====================
		PLAYER_PROP(int, pygmy, PYGMY)
		PLAYER_PROP(int, slime, SLIME)
		PLAYER_PROP(int, bunny, BUNNY)
		PLAYER_PROP(int, turtle, TURTLE)
		PLAYER_PROP(int, eater, EATER)
		PLAYER_PROP(int, penguin, PENGUIN)
		PLAYER_PROP(int, snowman, SNOWMAN)
		PLAYER_PROP(int, dino, DINO)
		PLAYER_PROP(int, hornet, HORNET)
		PLAYER_PROP(int, tiki, TIKI)
		PLAYER_PROP(int, parrot, PARROT)
		PLAYER_PROP(int, truffle, TRUFFLE)
		PLAYER_PROP(int, sapling, SAPLING)
		PLAYER_PROP(int, wisp, WISP)
		PLAYER_PROP(int, lizard, LIZARD)

		// ==================== MOUVEMENT ET MOBILITÉ ====================
		PLAYER_PROP(int, dashType, DASH_TYPE)
		PLAYER_PROP(int, dash, DASH)
		PLAYER_PROP(int, dashTime, DASH_TIME)
		PLAYER_PROP(int, timeSinceLastDashStarted, TIME_SINCE_LAST_DASH_START)
		PLAYER_PROP(int, dashDelay, DASH_DELAY)
		PLAYER_PROP(int, eocDash, EOC_DASH)
		PLAYER_PROP(int, spikedBoots, SPIKED_BOOTS)
		PLAYER_PROP(int, carpetFrame, CARPET_FRAME)
		PLAYER_PROP(int, carpetTime, CARPET_TIME)
		PLAYER_PROP(int, wings, WINGS)
		PLAYER_PROP(int, wingsLogic, WINGS_LOGIC)
		PLAYER_PROP(int, wingTimeMax, WING_TIME_MAX)
		PLAYER_PROP(int, wingFrame, WING_FRAME)
		PLAYER_PROP(int, wingFrameCounter, WING_FRAME_COUNTER)
		PLAYER_PROP(int, jump, JUMP)

		// ==================== STATISTIQUES ====================
		PLAYER_PROP(int, extraAccessorySlots, EXTRA_ACCESSORY_SLOTS)
		PLAYER_PROP(int, beetleOrbs, BEETLE_ORBS)
		PLAYER_PROP(int, solarShields, SOLAR_SHIELDS)
		PLAYER_PROP(int, solarCounter, SOLAR_COUNTER)
		PLAYER_PROP(int, nebulaLevelLife, NEBULA_LEVEL_LIFE)
		PLAYER_PROP(int, nebulaLevelMana, NEBULA_LEVEL_MANA)
		PLAYER_PROP(int, nebulaManaCounter, NEBULA_MANA_COUNTER)
		PLAYER_PROP(int, nebulaLevelDamage, NEBULA_LEVEL_DAMAGE)
		PLAYER_PROP(int, manaRegenBonus, MANA_REGEN_BONUS)
		PLAYER_PROP(int, maxMinions, MAX_MINIONS)
		PLAYER_PROP(int, numMinions, NUM_MINIONS)
		PLAYER_PROP(int, statDefense, STAT_DEFENSE)
		PLAYER_PROP(int, statLifeMax, STAT_LIFE_MAX)
		PLAYER_PROP(int, statLifeMax2, STAT_LIFE_MAX2)
		PLAYER_PROP(int, statLife, STAT_LIFE)
		PLAYER_PROP(int, statMana, STAT_MANA)
		PLAYER_PROP(int, statManaMax, STAT_MANA_MAX)
		PLAYER_PROP(int, statManaMax2, STAT_MANA_MAX2)
		PLAYER_PROP(int, lifeRegen, LIFE_REGEN)
		PLAYER_PROP(int, lifeRegenCount, LIFE_REGEN_COUNT)
		PLAYER_PROP(int, manaRegen, MANA_REGEN)
		PLAYER_PROP(int, manaRegenCount, MANA_REGEN_COUNT)
		PLAYER_PROP(int, meleeCrit, MELEE_CRIT)
		PLAYER_PROP(int, magicCrit, MAGIC_CRIT)
		PLAYER_PROP(int, rangedCrit, RANGED_CRIT)

		
};

#undef PLAYER_PROP