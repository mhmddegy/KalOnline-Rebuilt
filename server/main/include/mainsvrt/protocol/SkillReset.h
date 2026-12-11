#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace mainsvrt { namespace protocol {
namespace main_to_client {namespace skill_reset {
enum class NoticeMode:std::uint8_t {Refunded=0,Forced=1};
enum class Result:std::uint8_t {Success=0,MissingScroll=1};
constexpr std::uint8_t result=110,completedAction=29;
}}
namespace main_to_db {namespace skill_reset {constexpr std::uint8_t itemReason=9;}}
bool DecodeIndividualSkillReset(std::uint8_t row,const std::uint8_t* data,std::size_t size,std::uint8_t& index) noexcept;
std::array<std::uint8_t,5> EncodeSkillResetNotice(std::uint8_t index,main_to_client::skill_reset::NoticeMode mode);
std::array<std::uint8_t,11> EncodeSkillResetWrite(std::uint32_t playerId,std::uint8_t index,std::int32_t rank,std::int32_t points);
std::array<std::uint8_t,5> EncodeBulkSkillResetResult(main_to_client::skill_reset::Result result);
std::array<std::uint8_t,8> EncodeBulkSkillResetAction(std::uint32_t actorId);
}}
