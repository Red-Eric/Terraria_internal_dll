#pragma once

#include <cstdint>
#include "../type.hpp"

class NPC {
public:
	static constexpr uintptr_t POS_X = 0x0020;
	static constexpr uintptr_t POS_Y = 0x0024;

	static constexpr uintptr_t WIDTH = 0x0010;
	static constexpr uintptr_t HEIGHT = 0x0014;

	static constexpr uintptr_t HEALTH = 0x0118;

	static constexpr uintptr_t ACTIVE = 0x0188;
	static constexpr uintptr_t DONT_TAKE_DAMAGE = 0x01C9;
	static constexpr uintptr_t FRIENDLY = 0x01CE;

	static constexpr uintptr_t ARRAY_LENGTH = 0x04;
	static constexpr uintptr_t ARRAY_DATA = 0x08;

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

#define NPC_PROP(Type, name, offset)                                     \
	Type get_##name() const { return read<Type>(offset); }               \
	void set_##name(Type value) { write<Type>(offset, value); }

public:
	NPC_PROP(float, posX, POS_X)
		NPC_PROP(float, posY, POS_Y)

		Vector2 get_position() const { return read<Vector2>(POS_X); }
	void set_position(Vector2 value) { write<Vector2>(POS_X, value); }

	NPC_PROP(int, width, WIDTH)
		NPC_PROP(int, height, HEIGHT)

		NPC_PROP(int, health, HEALTH)

		NPC_PROP(bool, active, ACTIVE)
		NPC_PROP(bool, dontTakeDamage, DONT_TAKE_DAMAGE)
		NPC_PROP(bool, friendly, FRIENDLY)
};

#undef NPC_PROP