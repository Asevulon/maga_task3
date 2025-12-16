#pragma once

#include <vector>
#include <string>

using bit_t = int;
using bitseq = std::vector<bit_t>;

inline std::string to_string(const bitseq &bits)
{
    std::string res;
    res.reserve(bits.size());
    for (const auto &b : bits)
        res += b + '0';
    return res;
}