#pragma once

struct Vector2
{
	float x;
	float y;
};

using CanHitEntity_t = bool(__fastcall*)(std::uint32_t source, std::uint32_t target);