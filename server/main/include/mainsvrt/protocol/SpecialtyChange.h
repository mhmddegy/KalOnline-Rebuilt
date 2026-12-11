#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
namespace mainsvrt { namespace protocol {
namespace main_to_client { namespace specialty_change {
constexpr std::uint8_t changed=38,result=106,completedAction=28;
enum class Result:std::uint8_t {Success=0,Rejected=1};
}}
namespace main_to_db { namespace specialty_change {constexpr std::uint8_t itemReason=9;}}
//Original empty-body decoder leaves a stackBYTE untouched. This bounded decoder
//does not manufacture that undefined selector; malformed parity remains open.
bool DecodeSpecialtyChange(std::uint8_t row,const std::uint8_t* data,std::size_t size,std::uint8_t& selector) noexcept;
std::array<std::uint8_t,5> EncodeSpecialtyChanged(std::uint8_t specialty);
std::array<std::uint8_t,5> EncodeSpecialtyChangeResult(main_to_client::specialty_change::Result result);
std::array<std::uint8_t,8> EncodeSpecialtyChangeWrite(std::uint32_t playerId,std::uint8_t branchMask);
std::array<std::uint8_t,8> EncodeSpecialtyChangeAction(std::uint32_t actorId);
}}
