#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <vector>

namespace mainsvrt {

// Money's solo-owner bonus uses low-DWORD IMUL, signed IDIV and DWORD ADD.
inline std::uint32_t ApplySoloMoneyDropBonus(std::uint32_t count, std::uint64_t extendedMagicState) noexcept
{
    if (!(extendedMagicState & 5u)) return count;
    const auto product = count * 20u;
    const auto signedProduct = static_cast<std::int64_t>(product) -
        ((product & 0x80000000u) ? (std::int64_t{1} << 32) : 0);
    return count + static_cast<std::uint32_t>(signedProduct / 100);
}

class CItemGroups {
public:
    struct Entry {
        int threshold = 0;
        int itemIndex = 0;
        int prefix = 0;
        int count = 1;
    };

    struct Child {
        int threshold;
        int groupIndex;
        bool resolved = false;
    };

    bool RegisterGroup(int index, std::vector<Entry> entries);
    bool RegisterItemGroup(int index, std::vector<Child> children);
    const Entry* Select(int index, const std::function<std::uint32_t()>& draw) const;
    const Entry* SelectFirstChild(int index, const std::function<std::uint32_t()>& draw) const;

private:
    std::map<int, std::vector<Entry>> groups_;
    std::map<int, std::vector<Child>> itemGroups_;
};

} // namespace mainsvrt
