#include "dbsvrt/protocol/Packet.h"

#include <algorithm>
#include <cstdarg>
#include <cstring>

namespace dbsvrt { namespace protocol {

namespace {

bool HasBytes(const u8* cursor, const u8* end, std::size_t size)
{
    return cursor <= end && static_cast<std::size_t>(end - cursor) >= size;
}

template <typename T>
bool ReadPod(const u8*& cursor, const u8* end, T& value)
{
    if (!HasBytes(cursor, end, sizeof(value))) return false;
    std::memcpy(&value, cursor, sizeof(value));
    cursor += sizeof(value);
    return true;
}

} // namespace

const char* ToString(DbOpcode opcode)
{
    switch (opcode) {
    case DbOpcode::DelPlayer: return "DelPlayer";
    case DbOpcode::LoadPlayer: return "LoadPlayer";
    case DbOpcode::SaveAllProperty: return "SaveAllProperty";
    case DbOpcode::DeleteItem: return "DeleteItem";
    case DbOpcode::PutOnItem: return "PutOnItem";
    case DbOpcode::PutOffItem: return "PutOffItem";
    case DbOpcode::InsertItem: return "InsertItem";
    case DbOpcode::UpdateItemPid: return "UpdateItemPid";
    case DbOpcode::UpdateItemNum: return "UpdateItemNum";
    case DbOpcode::InsertSkill: return "InsertSkill";
    case DbOpcode::SkillUp: return "SkillUp";
    case DbOpcode::PutInStorage: return "PutInStorage";
    case DbOpcode::PutOutStorage: return "PutOutStorage";
    case DbOpcode::InsertQuestFlag: return "InsertQuestFlag";
    case DbOpcode::UpdateQuestFlag: return "UpdateQuestFlag";
    case DbOpcode::SaveSpecialty: return "SaveSpecialty";
    case DbOpcode::UpdateProperty: return "UpdateProperty";
    case DbOpcode::UpdateItemXValue: return "UpdateItemXValue";
    case DbOpcode::UpdateItemCurEnd: return "UpdateItemCurEnd";
    case DbOpcode::UpdateItemPrefix: return "UpdateItemPrefix";
    case DbOpcode::UpdateTransformItem: return "UpdateTransformItem";
    case DbOpcode::UpdateItemInfo: return "UpdateItemInfo";
    case DbOpcode::SkillRedistribute: return "SkillRedistribute";
    case DbOpcode::GuildAllianceCreate: return "GuildAllianceCreate";
    case DbOpcode::GuildAllianceJoin: return "GuildAllianceJoin";
    case DbOpcode::SaveBuffRemain: return "SaveBuffRemain";
    case DbOpcode::GuildAllianceDelete: return "GuildAllianceDelete";
    case DbOpcode::GuildCastleSetTax: return "GuildCastleSetTax";
    case DbOpcode::UpdateItemUpgrade: return "UpdateItemUpgrade";
    case DbOpcode::ProcessFriend: return "ProcessFriend";
    case DbOpcode::MailUpdate: return "MailUpdate";
    case DbOpcode::WriteCallback: return "WriteCallback";
    case DbOpcode::Login: return "Login";
    case DbOpcode::NewPlayer: return "NewPlayer";
    case DbOpcode::InitCodepage: return "InitCodepage";
    case DbOpcode::SaveRevivalPt: return "SaveRevivalPt";
    case DbOpcode::EventSave: return "EventSave";
    case DbOpcode::CheckEventPlayerName: return "CheckEventPlayerName";
    case DbOpcode::GuildCreateSecedeCheck: return "GuildCreateSecedeCheck";
    case DbOpcode::GuildSecedeCheck: return "GuildSecedeCheck";
    case DbOpcode::GuildSameNameCheck: return "GuildSameNameCheck";
    case DbOpcode::GuildCreate: return "GuildCreate";
    case DbOpcode::GuildConflux: return "GuildConflux";
    case DbOpcode::GuildSecederDelete: return "GuildSecederDelete";
    case DbOpcode::GuildSeceder: return "GuildSeceder";
    case DbOpcode::GuildAppointment: return "GuildAppointment";
    case DbOpcode::GuildDissolution: return "GuildDissolution";
    case DbOpcode::GuildTitleChange: return "GuildTitleChange";
    case DbOpcode::GuildTodayMessageChange: return "GuildTodayMessageChange";
    case DbOpcode::GuildAddExp: return "GuildAddExp";
    case DbOpcode::GuildSetRankPermissions: return "GuildSetRankPermissions";
    case DbOpcode::CheckNewPlayer: return "CheckNewPlayer";
    case DbOpcode::LoadPlayerByName: return "LoadPlayerByName";
    case DbOpcode::CreatePlayer: return "CreatePlayer";
    case DbOpcode::InsertPKBulletin: return "InsertPKBulletin";
    case DbOpcode::LoadPKBulletin: return "LoadPKBulletin";
    case DbOpcode::LoadGuildCastle: return "LoadGuildCastle";
    case DbOpcode::WarInit: return "WarInit";
    case DbOpcode::GuildSetExp: return "GuildSetExp";
    case DbOpcode::GuildAllianceSetDate: return "GuildAllianceSetDate";
    case DbOpcode::GuildWarInsert: return "GuildWarInsert";
    case DbOpcode::GuildWarClear: return "GuildWarClear";
    case DbOpcode::GuildCastleSetTaxRate: return "GuildCastleSetTaxRate";
    case DbOpcode::GuildCastleSetGuild: return "GuildCastleSetGuild";
    case DbOpcode::GuildCastleSetGateLimit: return "GuildCastleSetGateLimit";
    case DbOpcode::ProcessMLM: return "ProcessMLM";
    case DbOpcode::ProcessShortcut: return "ProcessShortcut";
    case DbOpcode::CheckGuildStandard: return "CheckGuildStandard";
    case DbOpcode::UpdateGuildStandard: return "UpdateGuildStandard";
    case DbOpcode::LoadTeleport: return "LoadTeleport";
    case DbOpcode::ProcessTeleport: return "ProcessTeleport";
    case DbOpcode::ChangePlayerName: return "ChangePlayerName";
    case DbOpcode::ChangeGuildName: return "ChangeGuildName";
    case DbOpcode::InsertStatistics: return "InsertStatistics";
    case DbOpcode::UpdatePlayerFaceHair: return "UpdatePlayerFaceHair";
    case DbOpcode::NoopCDBCommand: return "NoopCDBCommand";
    case DbOpcode::LoadEventPID: return "LoadEventPID";
    case DbOpcode::UpdateEventPID: return "UpdateEventPID";
    case DbOpcode::RestoreDeletedPlayer: return "RestoreDeletedPlayer";
    case DbOpcode::RestoreRestUserItem: return "RestoreRestUserItem";
    default: return "Unknown";
    }
}

const u8* ReadPacket(const void* packet, std::size_t packetSize, const char* format, ...)
{
    if (packet == nullptr || format == nullptr) return nullptr;

    const u8* cursor = static_cast<const u8*>(packet);
    const u8* end = cursor + packetSize;

    va_list args;
    va_start(args, format);
    for (const char* item = format; *item != '\0'; ++item) {
        switch (*item) {
        case 'b': {
            u8* value = va_arg(args, u8*);
            u8 raw = 0;
            if (value == nullptr || !ReadPod(cursor, end, raw)) {
                va_end(args);
                return nullptr;
            }
            *value = raw;
            break;
        }
        case 'w': {
            u16* value = va_arg(args, u16*);
            u16 raw = 0;
            if (value == nullptr || !ReadPod(cursor, end, raw)) {
                va_end(args);
                return nullptr;
            }
            *value = raw;
            break;
        }
        case 'd': {
            i32* value = va_arg(args, i32*);
            i32 raw = 0;
            if (value == nullptr || !ReadPod(cursor, end, raw)) {
                va_end(args);
                return nullptr;
            }
            *value = raw;
            break;
        }
        case 'I': {
            i64* value = va_arg(args, i64*);
            i64 raw = 0;
            if (value == nullptr || !ReadPod(cursor, end, raw)) {
                va_end(args);
                return nullptr;
            }
            *value = raw;
            break;
        }
        case 's': {
            const char** value = va_arg(args, const char**);
            if (value == nullptr) {
                va_end(args);
                return nullptr;
            }
            const u8* start = cursor;
            while (cursor < end && *cursor != 0) {
                ++cursor;
            }
            if (cursor == end) {
                va_end(args);
                return nullptr;
            }
            *value = reinterpret_cast<const char*>(start);
            ++cursor;
            break;
        }
        case 'm': {
            void* target = va_arg(args, void*);
            const int length = va_arg(args, int);
            if (target == nullptr || length < 0 || !HasBytes(cursor, end, static_cast<std::size_t>(length))) {
                va_end(args);
                return nullptr;
            }
            if (length > 0) {
                std::memcpy(target, cursor, static_cast<std::size_t>(length));
                cursor += length;
            }
            break;
        }
        default:
            va_end(args);
            return nullptr;
        }
    }
    va_end(args);

    return cursor;
}

PacketReader::PacketReader(const void* data, std::size_t size)
    : cursor_(static_cast<const u8*>(data)), end_(static_cast<const u8*>(data) + size), opcode_(DbOpcode::Unknown)
{
    if (size >= sizeof(DBPACKET)) {
        const DBPACKET* header = static_cast<const DBPACKET*>(data);
        opcode_ = static_cast<DbOpcode>(header->opcode);
        cursor_ += sizeof(DBPACKET);
    }
}

PacketReader::PacketReader(const void* payload, std::size_t payloadSize, DbOpcode opcode)
    : cursor_(static_cast<const u8*>(payload)), end_(static_cast<const u8*>(payload) + payloadSize), opcode_(opcode)
{
}

bool PacketReader::ReadU8(u8& value)
{
    if (Remaining() < sizeof(value)) return false;
    value = *cursor_++;
    return true;
}

bool PacketReader::ReadU16(u16& value)
{
    if (Remaining() < sizeof(value)) return false;
    std::memcpy(&value, cursor_, sizeof(value));
    cursor_ += sizeof(value);
    return true;
}

bool PacketReader::ReadU32(u32& value)
{
    if (Remaining() < sizeof(value)) return false;
    std::memcpy(&value, cursor_, sizeof(value));
    cursor_ += sizeof(value);
    return true;
}

bool PacketReader::ReadU64(u64& value)
{
    if (Remaining() < sizeof(value)) return false;
    std::memcpy(&value, cursor_, sizeof(value));
    cursor_ += sizeof(value);
    return true;
}

bool PacketReader::ReadI32(i32& value)
{
    u32 raw = 0;
    if (!ReadU32(raw)) return false;
    value = static_cast<i32>(raw);
    return true;
}

bool PacketReader::ReadI64(i64& value)
{
    u64 raw = 0;
    if (!ReadU64(raw)) return false;
    value = static_cast<i64>(raw);
    return true;
}

bool PacketReader::ReadString(std::string& value)
{
    u16 length = 0;
    if (!ReadU16(length) || Remaining() < length) return false;
    value.assign(reinterpret_cast<const char*>(cursor_), reinterpret_cast<const char*>(cursor_ + length));
    cursor_ += length;
    return true;
}

bool PacketReader::ReadCString(std::string& value)
{
    const u8* start = cursor_;
    while (cursor_ < end_ && *cursor_ != 0) {
        ++cursor_;
    }
    if (cursor_ == end_) return false;
    value.assign(reinterpret_cast<const char*>(start), reinterpret_cast<const char*>(cursor_));
    ++cursor_;
    return true;
}

const void* PacketReader::CurrentData() const
{
    return cursor_;
}

std::size_t PacketReader::Remaining() const
{
    return static_cast<std::size_t>(end_ - cursor_);
}

DbOpcode PacketReader::Opcode() const
{
    return opcode_;
}

PacketWriter::PacketWriter(DbOpcode opcode)
{
    DBPACKET header = {};
    header.size = sizeof(DBPACKET);
    header.opcode = static_cast<u8>(opcode);
    bytes_.resize(sizeof(header));
    std::memcpy(bytes_.data(), &header, sizeof(header));
}

void PacketWriter::WriteU8(u8 value) { bytes_.push_back(value); }
void PacketWriter::WriteU16(u16 value) { WritePod(value); }
void PacketWriter::WriteU32(u32 value) { WritePod(value); }
void PacketWriter::WriteI32(i32 value) { WritePod(value); }

void PacketWriter::WriteString(const std::string& value)
{
    const std::size_t clamped = std::min<std::size_t>(value.size(), 0xffff);
    WriteU16(static_cast<u16>(clamped));
    bytes_.insert(bytes_.end(), value.begin(), value.begin() + clamped);
}

const std::vector<u8>& PacketWriter::Bytes()
{
    DBPACKET* header = reinterpret_cast<DBPACKET*>(bytes_.data());
    header->size = static_cast<u16>(std::min<std::size_t>(bytes_.size(), 0xffff));
    return bytes_;
}

template <typename T>
void PacketWriter::WritePod(T value)
{
    const u8* first = reinterpret_cast<const u8*>(&value);
    bytes_.insert(bytes_.end(), first, first + sizeof(value));
}

} } // namespace dbsvrt::protocol
