#include "mainsvrt/protocol/PlayerModifierPackets.h"
#include "mainsvrt/world/PlayerModifiers.h"

#include <vector>

bool RunPlayerModifierPacketTests()
{
    using namespace mainsvrt;
    PlayerModifierNotice notice;
    notice.property = ItemModifierProperty::Strength;
    notice.shape = PlayerModifierNoticeShape::AttributeAndWords;
    notice.values = {{70,19,25,38,0,0}};
    notice.count = 4;
    const std::vector<std::uint8_t> strength{11,0,69,0,70,19,0,25,0,38,0};
    if (protocol::EncodePlayerModifierNotice(notice) != strength) return false;
    notice.property = ItemModifierProperty::Intelligence;
    notice.values = {{257,-3,-2,1,2,3}};
    notice.count = 6;
    const std::vector<std::uint8_t> intelligence{15,0,69,2,1,253,255,254,255,1,0,2,0,3,0};
    if (protocol::EncodePlayerModifierNotice(notice) != intelligence) return false;
    notice.property = ItemModifierProperty::MaximumHp;
    notice.shape = PlayerModifierNoticeShape::Words;
    notice.values = {{65537,65538,0,0,0,0}};
    notice.count = 2;
    const std::vector<std::uint8_t> hp{8,0,69,5,1,0,2,0};
    if (protocol::EncodePlayerModifierNotice(notice) != hp) return false;
    notice.property = ItemModifierProperty::MovementSpeed;
    notice.shape = PlayerModifierNoticeShape::Movement;
    notice.values[0] = -1;
    notice.count = 1;
    const std::vector<std::uint8_t> movement{10,0,72,0x78,0x56,0x34,0x12,32,255,255};
    if (protocol::EncodePlayerModifierNotice(notice,0x12345678) != movement) return false;
    notice.count = 0;
    return protocol::EncodePlayerModifierNotice(notice).empty();
}
