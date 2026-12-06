#pragma once
#include <Windows.h>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

namespace Scanner {

    inline std::vector<int> parse(const char* sig) {
        std::vector<int> bytes;
        std::istringstream ss(sig);
        std::string tok;
        while (ss >> tok)
            bytes.push_back(tok[0] == '?' ? -1 : std::stoi(tok, nullptr, 16));
        return bytes;
    }

    inline std::uint8_t* find(const char* sig) {
        const auto pat = parse(sig);
        const DWORD exec = PAGE_EXECUTE_READ | PAGE_EXECUTE_READWRITE | PAGE_EXECUTE_WRITECOPY;

        MEMORY_BASIC_INFORMATION mbi{};
        std::uintptr_t addr = 0;

        while (VirtualQuery(reinterpret_cast<LPCVOID>(addr), &mbi, sizeof(mbi))) {
            if (mbi.State == MEM_COMMIT && (mbi.Protect & exec) && !(mbi.Protect & PAGE_GUARD)) {
                auto* base = static_cast<std::uint8_t*>(mbi.BaseAddress);
                if (mbi.RegionSize >= pat.size()) {
                    for (std::size_t i = 0; i <= mbi.RegionSize - pat.size(); ++i) {
                        std::size_t j = 0;
                        while (j < pat.size() && (pat[j] == -1 || base[i + j] == pat[j]))
                            ++j;
                        if (j == pat.size())
                            return base + i;
                    }
                }
            }
            addr = reinterpret_cast<std::uintptr_t>(mbi.BaseAddress) + mbi.RegionSize;
        }
        return nullptr;
    }
}