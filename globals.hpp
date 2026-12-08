#pragma once
#include <iostream>
#include <cstdint>
#include <vector>
#include "class/npc.hpp"

namespace global
{
    inline std::uint32_t basePlayer = 0x0;
    inline std::uint32_t fastTime = 0x0;
    inline std::uint32_t entitylistArray = 0x0;
    inline std::uint32_t removeAmmoaddrss = 0x0;

    inline std::uint32_t timeAddrss = 0x0;
    inline std::uint32_t dayTimeAddrss = 0x0;


    inline CanHitEntity_t canHitEntity = nullptr;


    inline std::vector<NPC*> validetarget = {};

}