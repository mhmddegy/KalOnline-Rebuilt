#include "dbsvrt/net/DBSocket.h"

#include "dbsvrt/config/DBConfig.h"
#include "dbsvrt/net/SyncPacket.h"
#include "dbsvrt/protocol/D2SOpcodes.h"

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <limits>
#include <mutex>
#include <string>
#include <vector>

#if defined(_MSC_VER)
#include <intrin.h>
#endif

namespace dbsvrt { namespace net {

int CSocket::s_lastInsertedItemId_ = 0;

namespace {

constexpr u8 kMailResponseOpcode = protocol::ToWire(protocol::D2SOpcode::MailUpdate);
constexpr u8 kMailSendResultMode = 1;
constexpr u8 kPlainMailCategory = 0;
constexpr u8 kAttachedMailCategory = 1;
constexpr u8 kMailSendAbortInsufficient = 3;
constexpr u8 kMailSendAbortMissingItem = 4;
constexpr u8 kMailSendAbortWriteFailure = 5;
constexpr u8 kMailSendAbortNoPlayer = 6;
constexpr u8 kMailErrorMode = 5;
constexpr u8 kMailAttachmentMode = 11;
constexpr int kMailAttachmentClaimReason = 51;
std::mutex itemIdMutex;
namespace mail_mode_from_main {
constexpr u8 send = 0;
constexpr u8 settleSend = 1;
constexpr u8 reserveClaim = 7;
constexpr u8 settleClaim = 8;
}
constexpr u8 kNewPlayerResponseOpcode = protocol::ToWire(protocol::D2SOpcode::NewPlayer);
constexpr u8 kEventResponseOpcode = protocol::ToWire(protocol::D2SOpcode::Event);
constexpr u8 kGuildCreateSecedeCheckResponseOpcode = protocol::ToWire(protocol::D2SOpcode::GuildCreateSecedeCheck);
constexpr u8 kGuildSecedeCheckResponseOpcode = protocol::ToWire(protocol::D2SOpcode::GuildSecedeCheck);
constexpr u8 kGuildSameNameCheckResponseOpcode = protocol::ToWire(protocol::D2SOpcode::GuildSameNameCheck);
constexpr u8 kProcessFriendResponseOpcode = protocol::ToWire(protocol::D2SOpcode::ProcessFriend);
constexpr u8 kLoadPlayerByNameResponseOpcode = protocol::ToWire(protocol::D2SOpcode::LoadPlayerByName);
constexpr u8 kLoadPKBulletinResponseOpcode = protocol::ToWire(protocol::D2SOpcode::LoadPKBulletin);
constexpr u8 kLoadGuildCastleResponseOpcode = protocol::ToWire(protocol::D2SOpcode::LoadGuildCastle);
constexpr u8 kWarInitResponseOpcode = protocol::ToWire(protocol::D2SOpcode::WarInit);
constexpr u8 kProcessShortcutResponseOpcode = protocol::ToWire(protocol::D2SOpcode::ProcessShortcut);
constexpr u8 kGuildStandardResponseOpcode = protocol::ToWire(protocol::D2SOpcode::GuildStandard);
constexpr u8 kLoadTeleportResponseOpcode = protocol::ToWire(protocol::D2SOpcode::LoadTeleport);
constexpr u8 kSetTeleportResponseOpcode = protocol::ToWire(protocol::D2SOpcode::SetTeleport);
constexpr u8 kChangePlayerNameResponseOpcode = protocol::ToWire(protocol::D2SOpcode::ChangePlayerName);
constexpr u8 kChangeGuildNameResponseOpcode = protocol::ToWire(protocol::D2SOpcode::ChangeGuildName);
constexpr u8 kLoadEventPIDResponseOpcode = protocol::ToWire(protocol::D2SOpcode::LoadEventPID);
constexpr u8 kRestoreDeletedPlayerResponseOpcode = protocol::ToWire(protocol::D2SOpcode::RestoreDeletedPlayer);
constexpr u8 kEndResponseOpcode = protocol::ToWire(protocol::D2SOpcode::End);
constexpr u8 kEndNewPlayerResponseOpcode = protocol::ToWire(protocol::D2SOpcode::End) | protocol::ToWire(protocol::D2SOpcode::NewPlayer);
constexpr u8 kVersionResponseOpcode = protocol::ToWire(protocol::D2SOpcode::Version);

bool IsAllowedSubNet(in_addr address)
{
    if (config::CDBConfig::s_vSubNet.empty()) return true;

    for (std::vector<config::IPAddrMask>::const_iterator it = config::CDBConfig::s_vSubNet.begin();
         it != config::CDBConfig::s_vSubNet.end();
         ++it) {
        if ((address.S_un.S_addr & it->m_nMask) == it->m_nAddr) return true;
    }

    return false;
}

class OriginalPacketBuilder {
public:
    explicit OriginalPacketBuilder(u8 opcode)
        : bytes_(sizeof(protocol::DBPACKET))
    {
        Header()->opcode = opcode;
    }

    std::size_t AddCount()
    {
        const std::size_t offset = bytes_.size();
        AddU8(0);
        return offset;
    }

    std::size_t AddU16Placeholder()
    {
        const std::size_t offset = bytes_.size();
        AddU16(0);
        return offset;
    }

    void IncrementCount(std::size_t offset)
    {
        if (offset < bytes_.size() && bytes_[offset] < 0xff) ++bytes_[offset];
    }

    void SetU8(std::size_t offset, u8 value)
    {
        if (offset < bytes_.size()) bytes_[offset] = value;
    }

    void SetU16(std::size_t offset, u16 value)
    {
        if (offset + sizeof(value) <= bytes_.size()) {
            std::memcpy(bytes_.data() + offset, &value, sizeof(value));
        }
    }

    void SetI32(std::size_t offset, int value)
    {
        const i32 raw = static_cast<i32>(value);
        if (offset + sizeof(raw) <= bytes_.size()) {
            std::memcpy(bytes_.data() + offset, &raw, sizeof(raw));
        }
    }

    void AddU8(int value) { bytes_.push_back(static_cast<u8>(value)); }
    void AddU16(int value) { AddPod(static_cast<u16>(value)); }
    void AddI32(int value) { AddPod(static_cast<i32>(value)); }
    void AddI64(i64 value) { AddPod(value); }

    void AddBytes(const void* data, std::size_t size)
    {
        const u8* first = static_cast<const u8*>(data);
        bytes_.insert(bytes_.end(), first, first + size);
    }

    void AddString(const std::string& value)
    {
        bytes_.insert(bytes_.end(), value.begin(), value.end());
        bytes_.push_back(0);
    }

    const std::vector<u8>& Bytes()
    {
        Header()->size = static_cast<u16>(bytes_.size());
        return bytes_;
    }

    std::size_t Size() const { return bytes_.size(); }

private:
    protocol::DBPACKET* Header()
    {
        return reinterpret_cast<protocol::DBPACKET*>(bytes_.data());
    }

    template <typename T>
    void AddPod(T value)
    {
        const u8* first = reinterpret_cast<const u8*>(&value);
        bytes_.insert(bytes_.end(), first, first + sizeof(value));
    }

    std::vector<u8> bytes_;
};

void AppendMailItemForOpen(database::CDB& db, OriginalPacketBuilder& packet)
{
    // Msg and the joined IID precede the explicitly projected attachment fields.
    packet.AddU16(db.GetInteger(3));
    packet.AddU8(db.GetInteger(4));
    packet.AddI32(db.GetInteger(5));
    packet.AddI32(db.GetInteger(6));
    for (SQLUSMALLINT column = 7; column <= 15; ++column) {
        packet.AddU8(db.GetInteger(column));
    }
    // SELECT i.* follows those 15 columns; Item ordinals 16 and 17 are
    // UpgrLevel/UpgrRate on the live schema and Special/Scale on older fixtures.
    packet.AddU8(db.GetInteger(31));
    packet.AddU8(db.GetInteger(32));
}

void AppendMailItemForReceive(const services::MailAttachmentItem& item, OriginalPacketBuilder& packet, int itemId)
{
    packet.AddU16(item.index);
    packet.AddI32(itemId);
    packet.AddU8(item.prefix);
    packet.AddI32(item.info);
    packet.AddI32(item.number);
    packet.AddBytes(item.extensions.data(), item.extensions.size());
}

struct LoginPlayerRow {
    int playerId;
    std::string name;
    int playerClass;
    int level;
    int guildId;
    int strength;
    int health;
    int intelligence;
    int wisdom;
    int dexterity;
    int face;
    int hair;
};

struct DeletedPlayerRow {
    int playerId;
    std::string name;
    int level;
    int playerClass;
    int dayLeft;
};

struct CreateRect {
    int left;
    int top;
    int right;
    int bottom;
};

struct GuildCastleRow {
    int castleId;
    int guildId;
    int tax;
    int taxRate;
    int gateLimit;
};

struct GuildWarRow {
    int guildId1;
    int guildId2;
    int leaderPlayerId;
};

int RandomBetweenInclusive(int minValue, int maxValue)
{
    if (maxValue <= minValue) return minValue;
    return minValue + (std::rand() % (maxValue - minValue + 1));
}

std::size_t RemainingPacketBytes(const void* base, std::size_t size, const u8* cursor)
{
    const u8* first = static_cast<const u8*>(base);
    if (cursor == nullptr || cursor < first) return 0;

    const std::size_t used = static_cast<std::size_t>(cursor - first);
    if (used > size) return 0;
    return size - used;
}

struct MailPostage {
    services::MailSendDebit debit;
    i32 senderId;
    bool valid;
};

bool ReadMailPostage(const protocol::PacketReader& reader, MailPostage& postage)
{
    const auto opcode = reader.Opcode();
    if (opcode != protocol::DbOpcode::DeleteItem && opcode != protocol::DbOpcode::UpdateItemNum) return false;

    postage.debit.exhaustsItem = opcode == protocol::DbOpcode::DeleteItem;
    const char* format = postage.debit.exhaustsItem ? "ddwdbddd" : "ddwdb";
    u8 reason = 0;
    i32 quantity = 0;
    i32 extraInfo = 0;
    i32 extraValue = 0;
    i32 extraPlayer = 0;
    const auto* end = protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), format, &postage.debit.itemId,
                                           &postage.senderId, &postage.debit.index, &quantity, &reason,
                                           &extraInfo, &extraValue, &extraPlayer);
    const i32 direction = postage.debit.exhaustsItem ? 1 : -1;
    const auto plain = services::plainMailPostage;
    const auto attached = services::attachmentMailPostage;
    if (end == nullptr || reason != services::mailPostageReason) return false;

    const bool validAmount = quantity == direction * plain || quantity == direction * attached;
    if (validAmount) postage.debit.amount = quantity * direction;
    postage.valid = validAmount && RemainingPacketBytes(reader.CurrentData(), reader.Remaining(), end) == 0 &&
        extraInfo == 0 && extraValue == 0 && extraPlayer == 0;
    return true;
}

struct AttachmentSourcePacket {
    services::MailSendSourceWrite item;
    i32 senderId;
    bool valid;
};

bool ReadAttachmentSource(const protocol::PacketReader& reader, AttachmentSourcePacket& source)
{
    const auto opcode = reader.Opcode();
    if (opcode != protocol::DbOpcode::UpdateItemPid && opcode != protocol::DbOpcode::UpdateItemNum) return false;
    i32 newPlayerId = 0;
    u8 reason = 0;
    source.item.split = opcode == protocol::DbOpcode::UpdateItemNum;
    const auto* end = source.item.split
        ? protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddwdb", &source.item.itemId, &source.senderId,
                               &source.item.index, &source.item.number, &reason)
        : protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddwbd", &source.item.itemId, &source.senderId,
                               &newPlayerId, &source.item.index, &reason, &source.item.number);
    if (end == nullptr || reason != services::mailDetachReason) return false;
    source.valid = RemainingPacketBytes(reader.CurrentData(), reader.Remaining(), end) == 0 &&
        source.item.itemId > 0 && source.item.index != 0 && source.senderId > 0 &&
        (source.item.split ? source.item.number < 0 : newPlayerId == 0 && source.item.number >= 0);
    return true;
}

struct ClaimWalletPacket {
    services::MailClaimWallet wallet;
    i32 playerId;
    bool valid;
};

bool ReadClaimWallet(const protocol::PacketReader& reader, ClaimWalletPacket& payment)
{
    const auto opcode = reader.Opcode();
    const u8* end = nullptr;
    u8 reason = 0;
    i32 number = 0;
    if (opcode == protocol::DbOpcode::UpdateItemNum) {
        end = protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddwdb", &payment.wallet.itemId,
                                   &payment.playerId, &payment.wallet.index, &number, &reason);
        if (end == nullptr || reason != kMailAttachmentClaimReason || number > 0) return false;
        payment.valid = number < 0 && number != std::numeric_limits<i32>::min();
        if (payment.valid) payment.wallet.amount = -number;
    } else if (opcode == protocol::DbOpcode::UpdateItemPid) {
        i32 newPlayerId = 0;
        end = protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddwbd", &payment.wallet.itemId,
                                   &payment.playerId, &newPlayerId, &payment.wallet.index, &reason, &number);
        if (end == nullptr || reason != kMailAttachmentClaimReason || newPlayerId != 0) return false;
        payment.wallet.detached = true;
        payment.valid = number == 0;
    } else {
        return false;
    }

    payment.valid = payment.valid && RemainingPacketBytes(reader.CurrentData(), reader.Remaining(), end) == 0 &&
        payment.playerId > 0 && payment.wallet.itemId > 0 && payment.wallet.index != 0;
    return true;
}

struct ClaimItemPacket {
    services::MailClaimWrite write;
    i32 playerId;
    bool valid;
};

bool ReadClaimItemWrite(const protocol::PacketReader& reader, ClaimItemPacket& claim)
{
    using Kind = services::MailClaimWriteKind;
    auto& write = claim.write;
    const auto* data = reader.CurrentData();
    const auto size = reader.Remaining();
    const u8* end = nullptr;
    u8 reason = 0;
    switch (reader.Opcode()) {
    case protocol::DbOpcode::UpdateItemNum:
        end = protocol::ReadPacket(data, size, "ddwdb", &write.itemId, &claim.playerId, &write.index, &write.amount, &reason);
        if (write.amount <= 0) return false;
        write.kind = Kind::CreditStack;
        claim.valid = true;
        break;
    case protocol::DbOpcode::DeleteItem: {
        i32 extraValue = 0;
        i32 extraPlayer = 0;
        end = protocol::ReadPacket(data, size, "ddwdbddd", &write.itemId, &claim.playerId, &write.index, &write.amount,
                                   &reason, &write.versionedInfo, &extraValue, &extraPlayer);
        write.kind = Kind::EraseSource;
        claim.valid = extraValue == 0 && extraPlayer == 0 && write.versionedInfo >= 0 &&
            write.versionedInfo <= 0xFF00 && (write.versionedInfo & 0xFF) == 0;
        break;
    }
    case protocol::DbOpcode::InsertItem: {
        u8 prefix = 0, maxEnd = 0, version = 0;
        i32 info = 0;
        end = protocol::ReadPacket(data, size, "dwbddbbdb", &write.itemId, &write.index, &prefix, &info, &write.amount,
                                   &maxEnd, &version, &claim.playerId, &reason);
        write.kind = Kind::CreateItem;
        claim.valid = prefix == 0 && info == 0 && maxEnd == 0 && version == 0;
        break;
    }
    case protocol::DbOpcode::UpdateItemPid: {
        i32 newPlayerId = 0;
        end = protocol::ReadPacket(data, size, "dddwbd", &write.itemId, &claim.playerId,
                                   &newPlayerId, &write.index, &reason, &write.amount);
        if (newPlayerId != claim.playerId || newPlayerId <= 0) return false;
        write.kind = Kind::TransferItem;
        claim.valid = true;
        break;
    }
    default:
        return false;
    }
    if (end == nullptr || reason != kMailAttachmentClaimReason) return false;
    claim.valid = claim.valid && RemainingPacketBytes(data, size, end) == 0 &&
        claim.playerId > 0 && write.itemId != 0 && write.index != 0 && write.amount > 0;
    return true;
}

bool ReadMailQueueSender(const protocol::PacketReader& reader, i32& senderId)
{
    if (reader.Opcode() != protocol::DbOpcode::MailUpdate) return false;

    i32 key = 0;
    u8 mode = 0;
    const auto* tail = protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbd", &key, &mode, &senderId);
    if (tail == nullptr) return false;
    const auto size = RemainingPacketBytes(reader.CurrentData(), reader.Remaining(), tail);
    if (mode == mail_mode_from_main::reserveClaim || mode == mail_mode_from_main::settleClaim) return true;
    if (mode == mail_mode_from_main::send) {
        u8 priority = 0;
        u8 category = 0;
        return protocol::ReadPacket(tail, size, "bb", &priority, &category) != nullptr &&
            (category == kPlainMailCategory || category == kAttachedMailCategory || category == services::claimProceedsCategory);
    }
    if (mode != mail_mode_from_main::settleSend) return false;

    i32 mailId = 0;
    u8 flag = 0;
    const auto* end = protocol::ReadPacket(tail, size, "db", &mailId, &flag);
    if (end == nullptr) return false;
    const auto remaining = RemainingPacketBytes(tail, size, end);
    return remaining == 0 ? flag == kMailSendAbortNoPlayer :
        (end[0] == kPlainMailCategory || end[0] == kAttachedMailCategory);
}

char* PutOriginalString(char* packet, const char* value)
{
    if (packet == nullptr) return nullptr;
    if (value == nullptr) value = "";
    do {
        *packet = *value;
        ++packet;
    } while (*value++ != '\0');
    return packet;
}

void AppendItemRow(database::CDB& db, OriginalPacketBuilder& packet)
{
    const int itemId = db.GetInteger(2);
    const int itemIndex = db.GetInteger(3);
    packet.AddU16(itemIndex);
    packet.AddI32(itemId);
    packet.AddU8(db.GetInteger(4));
    packet.AddI32(db.GetInteger(5));
    packet.AddI32(db.GetInteger(6));
    packet.AddU8(db.GetInteger(7));
    packet.AddU8(db.GetInteger(8));
    packet.AddU8(db.GetInteger(9));
    packet.AddU8(db.GetInteger(10));
    packet.AddU8(db.GetInteger(11));
    packet.AddU8(db.GetInteger(12));
    packet.AddU8(db.GetInteger(13));
    packet.AddU8(db.GetInteger(14));
    packet.AddU8(db.GetInteger(15));
    packet.AddU8(db.GetInteger(16));
    packet.AddU8(db.GetInteger(17));
}

void AppendGuildInfo(database::CDB& db, OriginalPacketBuilder& packet, int guildId, int includeAlliance)
{
    int allianceId = 0;
    db.Reset();
    if (db.Execute("SELECT * FROM Guild WHERE GID=%d", guildId) && db.Fetch()) {
        packet.AddString(db.GetString(2));
        packet.AddI32(db.GetInteger(3));
        packet.AddI32(db.GetInteger(4));
        packet.AddString(db.GetString(5));
        packet.AddString(db.GetString(6));
        packet.AddString(db.GetString(7));
        packet.AddString(db.GetString(8));
        packet.AddString(db.GetString(9));
        packet.AddString(db.GetString(10));
        packet.AddString(db.GetString(11));
        packet.AddI32(db.GetInteger(12));
        packet.AddI32(db.GetInteger(13));
        packet.AddI32(db.GetInteger(14));
        packet.AddI32(db.GetInteger(15));
        packet.AddI32(db.GetInteger(16));
        allianceId = db.GetInteger(17);
        packet.AddI32(allianceId);

        const std::size_t memberCount = packet.AddCount();
        db.Reset();
        if (db.Execute(
                "SELECT a.[PID],b.[Name],b.[Contribute],a.[Class],a.[ConnectTell],a.[Date] FROM GuildMember a, Player b WHERE a.GID=%d AND a.PID=b.PID",
                guildId)) {
            while (db.Fetch()) {
                packet.AddI32(db.GetInteger(1));
                packet.AddString(db.GetString(2));
                packet.AddU16(db.GetInteger(3));
                packet.AddU8(db.GetInteger(4));
                packet.AddU8(db.GetInteger(5));
                packet.AddI32(db.GetInteger(6));
                packet.IncrementCount(memberCount);
            }
        }

        if (includeAlliance && allianceId) {
            // F5 418F9E writes an independent detail flag before the row count.
            packet.AddU8(1);
            const std::size_t allianceCount = packet.AddCount();
            db.Reset();
            if (db.Execute("SELECT * FROM GuildAlliance WHERE GID1=%d", allianceId) && db.Fetch()) {
                constexpr int maxAllianceGuilds = 8;
                int alliedGuilds[maxAllianceGuilds] = {};
                for (int index = 0; index < maxAllianceGuilds; ++index) {
                    alliedGuilds[index] = db.GetInteger(static_cast<SQLUSMALLINT>(index + 1));
                }
                packet.AddI32(db.GetInteger(9));

                for (int index = 0; index < maxAllianceGuilds && alliedGuilds[index] != 0; ++index) {
                    db.Reset();
                    packet.AddI32(alliedGuilds[index]);
                    if (db.Execute(
                            "SELECT b.Name, a.Name FROM Player a, Guild b WHERE b.GID=%d AND a.PID=b.GID",
                            alliedGuilds[index])
                        && db.Fetch()) {
                        packet.AddString(db.GetString(1));
                        packet.AddString(db.GetString(2));
                    } else {
                        // Keep the stored GID and empty names when the descriptor lookup has no row.
                        packet.AddString({});
                        packet.AddString({});
                    }
                    packet.IncrementCount(allianceCount);
                }
            }
        } else {
            packet.AddU8(0);
        }
    }
}

} // namespace

CSocket::CSocket(system::Logger& logger)
    : CSocket(logger, in_addr())
{
}

CSocket::CSocket(system::Logger& logger, in_addr address)
    : logger_(logger),
      buffService_(db_),
      friendService_(db_),
      guildService_(db_),
      playerService_(db_),
      itemService_(db_),
      questService_(db_),
      skillService_(db_),
      address_(address),
      codepage_(0)
{
}

void CSocket::OnCreate()
{
    CIOSocket::OnCreate();

    logger_.Write(system::LogLevel::Info, "new connection %s", inet_ntoa(address_));
    if (!IsAllowedSubNet(address_)) {
        logger_.Write(system::LogLevel::Info, "IP %s is restricted", inet_ntoa(address_));
        Close();
    }

    int maxItemId = 0;
    if (OwnerSize() <= 1) {
        db_.Reset();
        int targetValue = 0;
        db_.BindCol(SQL_C_SLONG, &targetValue, 0, nullptr);
        if (db_.Execute("SELECT MAX([IID]) FROM Item") && db_.Fetch()) {
            maxItemId = targetValue != 0 ? targetValue : static_cast<int>(0x80000000u);
        }
        {
            std::lock_guard<std::mutex> guard(itemIdMutex);
            s_lastInsertedItemId_ = maxItemId;
        }
        if (maxItemId > 0x60000000) {
            logger_.Write(system::LogLevel::Error, "Item identity is %d. Prepare IID composition.", maxItemId);
        }
    }

    logger_.Write(system::LogLevel::Info, "max item ID(%x)", maxItemId);
    WriteOriginalPacket(
        kVersionResponseOpcode,
        "bddddb",
        6,
        static_cast<int>(config::CDBConfig::s_nTimeStamp),
        maxItemId,
        config::CDBConfig::s_nSystemFlags,
        config::CDBConfig::s_nSystem,
        config::CDBConfig::s_nEvent);
}

void CSocket::OnClose()
{
    mailAttachments_.Close();
    mailSend_.Close();
    logger_.Write(system::LogLevel::Info, "close connection %s", inet_ntoa(address_));
}

u8 CSocket::SynchronousKey(const protocol::DBPACKET* packet)
{
    const protocol::PacketReader reader(packet, packet->size);
    MailPostage postage = {};
    if (ReadMailPostage(reader, postage)) return static_cast<u8>(postage.senderId);
    AttachmentSourcePacket source = {};
    if (ReadAttachmentSource(reader, source)) return static_cast<u8>(source.senderId);
    ClaimWalletPacket payment = {};
    if (ReadClaimWallet(reader, payment)) return static_cast<u8>(payment.playerId);
    ClaimItemPacket claim = {};
    if (ReadClaimItemWrite(reader, claim)) return static_cast<u8>(claim.playerId);
    i32 senderId = 0;
    if (ReadMailQueueSender(reader, senderId)) return static_cast<u8>(senderId);
    return *static_cast<const u8*>(reader.CurrentData());
}

void CSocket::Process(const protocol::DBPACKET* packet, std::size_t packetSize)
{
    if (packet == nullptr || packetSize < sizeof(protocol::DBPACKET)) return;

    protocol::PacketReader reader(packet, packetSize);
    MailPostage postage = {};
    if (ReadMailPostage(reader, postage)) {
        if (!postage.valid) return;
        if (postage.debit.amount == services::plainMailPostage || !mailSend_.UsesLegacyAttachment(postage.senderId, 0)) {
            mailSend_.StageDebit(postage.senderId, postage.debit);
            return;
        }
    }
    AttachmentSourcePacket source = {};
    if (ReadAttachmentSource(reader, source)) {
        if (!source.valid) return;
        if (!mailSend_.UsesLegacyAttachment(source.senderId, source.item.itemId)) {
            mailSend_.StageSource(source.senderId, source.item);
            return;
        }
    }
    ClaimWalletPacket payment = {};
    if (ReadClaimWallet(reader, payment)) {
        if (payment.valid) mailAttachments_.StageWallet(payment.playerId, payment.wallet);
        return;
    }
    ClaimItemPacket claim = {};
    if (ReadClaimItemWrite(reader, claim)) {
        if (claim.valid) mailAttachments_.StageItemWrite(claim.playerId, claim.write);
        return;
    }

    switch (reader.Opcode()) {
    case protocol::DbOpcode::DelPlayer: {
        i32 playerId = 0;
        i32 accountId = 0;
        i32 requestId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &playerId, &accountId, &requestId) != nullptr) {
            DelPlayer(playerId, accountId, requestId);
        }
        break;
    }
    case protocol::DbOpcode::LoadPlayer: {
        i32 playerId = 0;
        i32 loadGuildId = 0;
        i32 accountId = 0;
        i32 requestId = 0;
        u8 guildDetailFlag = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddddb", &playerId, &loadGuildId, &accountId, &requestId, &guildDetailFlag) != nullptr) {
            LoadPlayer(playerId, loadGuildId, accountId, requestId, guildDetailFlag);
        }
        break;
    }
    case protocol::DbOpcode::SaveAllProperty: {
        const u8* payload = reinterpret_cast<const u8*>(packet) + sizeof(protocol::DBPACKET);
        const std::size_t payloadSize = packetSize - sizeof(protocol::DBPACKET);
        SaveAllProperty(payload, payloadSize);
        break;
    }
    case protocol::DbOpcode::DeleteItem: {
        i32 itemId = 0;
        i32 logId1 = 0;
        u16 logValue1 = 0;
        i32 logValue2 = 0;
        u8 logType = 0;
        i32 logValue3 = 0;
        i32 logValue4 = 0;
        i32 logId2 = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddwdbddd", &itemId, &logId1, &logValue1, &logValue2, &logType, &logValue3, &logValue4, &logId2) != nullptr) {
            DeleteItem(itemId, logId1, logValue1, logValue2, logType, logValue3, logValue4, logId2);
        }
        break;
    }
    case protocol::DbOpcode::PutOnItem: {
        i32 itemId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "d", &itemId) != nullptr) {
            PutOnItem(itemId);
        }
        break;
    }
    case protocol::DbOpcode::PutOffItem: {
        i32 itemId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "d", &itemId) != nullptr) {
            PutOffItem(itemId);
        }
        break;
    }
    case protocol::DbOpcode::InsertItem: {
        i32 itemId = 0;
        u16 index = 0;
        u8 prefix = 0;
        i32 info = 0;
        i32 number = 0;
        u8 maxEnd = 0;
        u8 setGem = 0;
        i32 playerId = 0;
        u8 logType = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dwbddbbdb", &itemId, &index, &prefix, &info, &number, &maxEnd, &setGem, &playerId, &logType) != nullptr) {
            if (logType != protocol::storageItemReason) {
                InsertItem(itemId, index, prefix, info, number, maxEnd, setGem, playerId, logType);
            }
        }
        break;
    }   
    case protocol::DbOpcode::UpdateItemPid: {
        i32 itemId = 0;
        i32 oldPlayerId = 0;
        i32 newPlayerId = 0;
        u16 index = 0;
        u8 logType = 0;
        i32 number = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddwbd", &itemId, &oldPlayerId, &newPlayerId, &index, &logType, &number) != nullptr) {
            UpdateItemPID(itemId, oldPlayerId, newPlayerId, index, number, logType);
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemNum: {
        i32 itemId = 0;
        i32 playerId = 0;
        u16 index = 0;
        i32 number = 0;
        u8 logType = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddwdb", &itemId, &playerId, &index, &number, &logType) != nullptr) {
            if (logType != protocol::storageItemReason || number <= 0) {
                UpdateItemNum(itemId, playerId, index, number, logType);
            }
        }
        break;
    }
    case protocol::DbOpcode::InsertSkill: {
        i32 playerId = 0;
        u8 skillIndex = 0;
        u16 skillPoint = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbw", &playerId, &skillIndex, &skillPoint) != nullptr) {
            InsertSkill(playerId, skillIndex, skillPoint);
        }
        break;
    }
    case protocol::DbOpcode::SkillUp: {
        i32 playerId = 0;
        u8 skillIndex = 0;
        u8 skillLevel = 0;
        u16 skillPoint = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbbw", &playerId, &skillIndex, &skillLevel, &skillPoint) != nullptr) {
            SkillUp(playerId, skillIndex, skillLevel, skillPoint);
        }
        break;
    }
    case protocol::DbOpcode::PutInStorage: {
        i32 itemId = 0;
        i32 playerId = 0;
        i32 accountId = 0;
        u8 updateType = 0;
        i32 number = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddbd", &itemId, &playerId, &accountId, &updateType, &number) != nullptr) {
            if (updateType == 0) PutInStorage(itemId, playerId, accountId, updateType, number);
        }
        break;
    }
    case protocol::DbOpcode::PutOutStorage: {
        i32 itemId = 0;
        i32 playerId = 0;
        u8 updateType = 0;
        i32 number = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddbd", &itemId, &playerId, &updateType, &number) != nullptr) {
            if (updateType == 0) PutOutStorage(itemId, playerId, updateType, number);
        }
        break;
    }
    case protocol::DbOpcode::InsertQuestFlag: {
        i32 playerId = 0;
        u16 quest = 0;
        u8 flag = 0;
        u8 clear = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dwbb", &playerId, &quest, &flag, &clear) != nullptr) {
            InsertQuestFlag(playerId, quest, flag, clear);
        }
        break;
    }
    case protocol::DbOpcode::UpdateQuestFlag: {
        i32 playerId = 0;
        u16 quest = 0;
        u8 flag = 0;
        u8 clear = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dwbb", &playerId, &quest, &flag, &clear) != nullptr) {
            UpdateQuestFlag(playerId, quest, flag, clear);
        }
        break;
    }
    case protocol::DbOpcode::SaveSpecialty: {
        i32 playerId = 0;
        u8 specialty = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "db", &playerId, &specialty) != nullptr) {
            SaveSpecialty(playerId, specialty);
        }
        break;
    }
    case protocol::DbOpcode::UpdateProperty: {
        i32 playerId = 0;
        u8 propertyType = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &playerId, &propertyType);
        if (tail != nullptr) {
            UpdateProperty(playerId, propertyType, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemXValue: {
        i32 itemId = 0;
        i32 playerId = 0;
        u8 propertyType = 0;
        u8 xValue = 0;
        u8 clearInfoFlag = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddbbb", &itemId, &playerId, &propertyType, &xValue, &clearInfoFlag) != nullptr) {
            UpdateItemXValue(itemId, playerId, propertyType, xValue, clearInfoFlag);
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemCurEnd: {
        i32 itemId = 0;
        i32 playerId = 0;
        u8 curEnd = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddb", &itemId, &playerId, &curEnd) != nullptr) {
            UpdateItemCurEnd(itemId, playerId, curEnd);
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemPrefix: {
        i32 itemId = 0;
        i32 playerId = 0;
        u8 newPrefix = 0;
        u8 clearInfoFlag = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddbb", &itemId, &playerId, &newPrefix, &clearInfoFlag) != nullptr) {
            UpdateItemPrefix(itemId, playerId, newPrefix, clearInfoFlag);
        }
        break;
    }
    case protocol::DbOpcode::UpdateTransformItem: {
        i32 itemId = 0;
        i32 playerId = 0;
        i32 exp = 0;
        u8 level = 0;
        u8 levelUp = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddbb", &itemId, &playerId, &exp, &level, &levelUp) != nullptr) {
            UpdateTransformItem(itemId, playerId, exp, level, levelUp);
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemInfo: {
        i32 itemId = 0;
        i32 playerId = 0;
        i32 info = 0;
        u8 setFlag = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "dddb", &itemId, &playerId, &info, &setFlag);
        if (tail != nullptr) {
            UpdateItemInfo(itemId, playerId, info, setFlag, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::SkillRedistribute: {
        i32 playerId = 0;
        u8 skillIndex = 0;
        u8 skillLevel = 0;
        u16 skillPoint = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbbw", &playerId, &skillIndex, &skillLevel, &skillPoint) != nullptr) {
            SkillRedistribute(playerId, skillIndex, skillLevel, skillPoint);
        }
        break;
    }
    case protocol::DbOpcode::GuildAllianceCreate: {
        i32 allianceId = 0;
        i32 date = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &allianceId, &date) != nullptr) {
            GuildAllianceCreate(allianceId, date);
        }
        break;
    }
    case protocol::DbOpcode::GuildAllianceJoin: {
        i32 allianceId = 0;
        i32 guildId = 0;
        u8 slot = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddb", &allianceId, &guildId, &slot) != nullptr) {
            GuildAllianceJoin(allianceId, guildId, slot);
        }
        break;
    }
    case protocol::DbOpcode::SaveBuffRemain: {
        i32 playerId = 0;
        u8 type = 0;
        i32 remain = 0;
        u8 updateType = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbdb", &playerId, &type, &remain, &updateType) != nullptr) {
            SaveBuffRemain(playerId, type, remain, updateType);
        }
        break;
    }
    case protocol::DbOpcode::GuildAllianceDelete: {
        i32 allianceId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "d", &allianceId) != nullptr) {
            GuildAllianceDelete(allianceId);
        }
        break;
    }
    case protocol::DbOpcode::GuildCastleSetTax: {
        i32 castleId = 0;
        i32 tax = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &castleId, &tax) != nullptr) {
            GuildCastleSetTax(castleId, tax);
        }
        break;
    }
    case protocol::DbOpcode::UpdateItemUpgrade: {
        i32 itemId = 0;
        i32 playerId = 0;
        u8 valueType = 0;
        u8 value = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddbb", &itemId, &playerId, &valueType, &value) != nullptr) {
            UpdateItemUpgrade(itemId, playerId, valueType, value);
        }
        break;
    }
    case protocol::DbOpcode::ProcessFriend: {
        i32 playerId = 0;
        u8 mode = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &playerId, &mode);
        if (tail != nullptr) {
            ProcessFriend(mode, playerId, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::MailUpdate: {
        i32 requestKey = 0;
        u8 mode = 0;
        i32 playerId = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        // The first field can be a mail ID. The player ID follows the mode.
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "dbd", &requestKey, &mode, &playerId);
        if (tail != nullptr) {
            MailUpdate(playerId, mode, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::WriteCallback:
        Close();
        break;
    case protocol::DbOpcode::Login: {
        i32 requestId = 0;
        i32 accountId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &requestId, &accountId) != nullptr) {
            Login(requestId, accountId);
        }
        break;
    }
    case protocol::DbOpcode::NewPlayer:
        NewPlayer(reader.CurrentData(), reader.Remaining());
        break;
    case protocol::DbOpcode::InitCodepage: {
        u8 codepage = 0;
        i32 unusedD1 = 0;
        u16 unusedW = 0;
        u8 unusedB1 = 0;
        i32 unusedD2 = 0;
        i32 unusedD3 = 0;
        u8 unusedB2 = 0;
        u8 unusedB3 = 0;
        i32 unusedD4 = 0;
        i32 unusedD5 = 0;
        const char* unusedString = nullptr;
        if (protocol::ReadPacket(
                reader.CurrentData(),
                reader.Remaining(),
                "bdwbddbbdds",
                &codepage,
                &unusedD1,
                &unusedW,
                &unusedB1,
                &unusedD2,
                &unusedD3,
                &unusedB2,
                &unusedB3,
                &unusedD4,
                &unusedD5,
                &unusedString)
            != nullptr) {
            InitCodepage(codepage);
        }
        break;
    }
    case protocol::DbOpcode::SaveRevivalPt: {
        i32 playerId = 0;
        u8 revivalId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "db", &playerId, &revivalId) != nullptr) {
            SaveRevivalPt(playerId, revivalId);
        }
        break;
    }
    case protocol::DbOpcode::EventSave: {
        i32 playerId = 0;
        u8 count = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &playerId, &count);
        if (tail != nullptr) {
            EventSave(playerId, count, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::CheckEventPlayerName: {
        i32 requestId = 0;
        u8 eventCode = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &requestId, &eventCode);
        if (tail != nullptr) {
            CheckEventPlayerName(requestId, eventCode, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::GuildCreateSecedeCheck: {
        i32 playerId = 0;
        u8 count = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &playerId, &count);
        if (tail != nullptr) {
            GuildCreateSecedeCheck(playerId, count, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::GuildSecedeCheck: {
        i32 playerId = 0;
        i32 targetPlayerId = 0;
        i32 guildId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &playerId, &targetPlayerId, &guildId) != nullptr) {
            GuildSecedeCheck(playerId, targetPlayerId, guildId);
        }
        break;
    }
    case protocol::DbOpcode::GuildSameNameCheck: {
        i32 playerId = 0;
        const char* guildName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ds", &playerId, &guildName) != nullptr) {
            GuildSameNameCheck(playerId, guildName);
        }
        break;
    }
    case protocol::DbOpcode::GuildCreate: {
        i32 guildId = 0;
        const char* guildName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ds", &guildId, &guildName) != nullptr) {
            GuildCreate(guildId, guildName);
        }
        break;
    }
    case protocol::DbOpcode::GuildConflux: {
        i32 guildId = 0;
        i32 playerId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &guildId, &playerId) != nullptr) {
            GuildConflux(guildId, playerId);
        }
        break;
    }
    case protocol::DbOpcode::GuildSecederDelete: {
        i32 playerId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "d", &playerId) != nullptr) {
            GuildSecederDelete(playerId);
        }
        break;
    }
    case protocol::DbOpcode::GuildSeceder: {
        i32 playerId = 0;
        i32 secedeDate = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &playerId, &secedeDate) != nullptr) {
            GuildSeceder(playerId, secedeDate);
        }
        break;
    }
    case protocol::DbOpcode::GuildAppointment: {
        i32 playerId = 0;
        u8 guildClass = 0;
        i32 date = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbd", &playerId, &guildClass, &date) != nullptr) {
            GuildAppointment(playerId, guildClass, date);
        }
        break;
    }
    case protocol::DbOpcode::GuildDissolution: {
        i32 guildId = 0;
        i32 secedeDate = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &guildId, &secedeDate) != nullptr) {
            GuildDissolution(guildId, secedeDate);
        }
        break;
    }
    case protocol::DbOpcode::GuildTitleChange: {
        i32 guildId = 0;
        u8 guildClass = 0;
        const char* title = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbs", &guildId, &guildClass, &title) != nullptr) {
            GuildTitleChange(guildId, guildClass, title);
        }
        break;
    }
    case protocol::DbOpcode::GuildTodayMessageChange: {
        i32 guildId = 0;
        const char* message = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ds", &guildId, &message) != nullptr) {
            GuildTodayMessageChange(guildId, message);
        }
        break;
    }
    case protocol::DbOpcode::GuildAddExp: {
        i32 guildId = 0;
        i32 playerId = 0;
        i32 exp = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &guildId, &playerId, &exp) != nullptr) {
            GuildAddExp(guildId, playerId, exp);
        }
        break;
    }
    case protocol::DbOpcode::GuildSetRankPermissions: {
        i32 guildId = 0;
        i32 subLeaderAble = 0;
        i32 centurionAble = 0;
        i32 tenAble = 0;
        i32 regularAble = 0;
        i32 tempAble = 0;
        if (protocol::ReadPacket(
                reader.CurrentData(),
                reader.Remaining(),
                "dddddd",
                &guildId,
                &subLeaderAble,
                &centurionAble,
                &tenAble,
                &regularAble,
                &tempAble)
            != nullptr) {
            GuildSetRankPermissions(guildId, subLeaderAble, centurionAble, tenAble, regularAble, tempAble);
        }
        break;
    }
    case protocol::DbOpcode::CheckNewPlayer: {
        i32 requestId = 0;
        u8 resultContext = 0;
        i32 accountId = 0;
        const char* classText = nullptr;
        const char* name = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbdss", &requestId, &resultContext, &accountId, &classText, &name) != nullptr) {
            CheckNewPlayer(requestId, resultContext, accountId, classText, name);
        }
        break;
    }
    case protocol::DbOpcode::LoadPlayerByName: {
        i32 requestId = 0;
        i32 resultContext = 0;
        i32 accountId = 0;
        const char* name = nullptr;
        const char* displayName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dddss", &requestId, &resultContext, &accountId, &name, &displayName) != nullptr) {
            LoadPlayerByName(requestId, resultContext, accountId, name, displayName);
        }
        break;
    }
    case protocol::DbOpcode::CreatePlayer: {
        i32 requestId = 0;
        i32 accountId = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "dd", &requestId, &accountId);
        if (tail != nullptr) {
            CreatePlayer(requestId, accountId, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::InsertPKBulletin: {
        const char* guildName = nullptr;
        const char* catchName = nullptr;
        const char* assassinName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "sss", &guildName, &catchName, &assassinName) != nullptr) {
            InsertPKBulletin(guildName, catchName, assassinName);
        }
        break;
    }
    case protocol::DbOpcode::LoadPKBulletin:
        LoadPKBulletin();
        break;
    case protocol::DbOpcode::LoadGuildCastle:
        LoadGuildCastle();
        break;
    case protocol::DbOpcode::WarInit:
        WarInit();
        break;
    case protocol::DbOpcode::GuildSetExp: {
        const char* guildName = nullptr;
        i32 exp = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "sd", &guildName, &exp) != nullptr) {
            GuildSetExp(guildName, exp);
        }
        break;
    }
    case protocol::DbOpcode::GuildAllianceSetDate: {
        i32 allianceId = 0;
        i32 date = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &allianceId, &date) != nullptr) {
            GuildAllianceSetDate(allianceId, date);
        }
        break;
    }
    case protocol::DbOpcode::GuildWarInsert: {
        i32 guildId1 = 0;
        i32 guildId2 = 0;
        i32 guildId3 = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &guildId1, &guildId2, &guildId3) != nullptr) {
            GuildWarInsert(guildId1, guildId2, guildId3);
        }
        break;
    }
    case protocol::DbOpcode::GuildWarClear:
        GuildWarClear();
        break;
    case protocol::DbOpcode::GuildCastleSetTaxRate: {
        i32 castleId = 0;
        u8 taxRate = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "db", &castleId, &taxRate) != nullptr) {
            GuildCastleSetTaxRate(castleId, taxRate);
        }
        break;
    }
    case protocol::DbOpcode::GuildCastleSetGuild: {
        i32 castleId = 0;
        i32 guildId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &castleId, &guildId) != nullptr) {
            GuildCastleSetGuild(castleId, guildId);
        }
        break;
    }
    case protocol::DbOpcode::GuildCastleSetGateLimit: {
        i32 castleId = 0;
        u8 gateLimit = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "db", &castleId, &gateLimit) != nullptr) {
            GuildCastleSetGateLimit(castleId, gateLimit);
        }
        break;
    }
    case protocol::DbOpcode::ProcessMLM: {
        i32 playerId = 0;
        u8 mode = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "db", &playerId, &mode);
        if (tail != nullptr) {
            ProcessMLM(mode, playerId, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::ProcessShortcut: {
        u8 mode = 0;
        i32 playerId = 0;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "bd", &mode, &playerId);
        if (tail != nullptr) {
            ProcessShortcut(mode, playerId, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::CheckGuildStandard: {
        i32 requestId = 0;
        i32 guildId = 0;
        i32 standardHighBits = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &requestId, &guildId, &standardHighBits) != nullptr) {
            CheckGuildStandard(requestId, guildId, standardHighBits);
        }
        break;
    }
    case protocol::DbOpcode::UpdateGuildStandard: {
        i32 requestId = 0;
        i32 guildId = 0;
        i32 standard = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &requestId, &guildId, &standard) != nullptr) {
            UpdateGuildStandard(requestId, guildId, standard);
        }
        break;
    }
    case protocol::DbOpcode::LoadTeleport: {
        i32 requestId = 0;
        i32 playerId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &requestId, &playerId) != nullptr) {
            LoadTeleport(requestId, playerId);
        }
        break;
    }
    case protocol::DbOpcode::ProcessTeleport: {
        i32 playerId = 0;
        u8 mode = 0;
        const char* locName = nullptr;
        const void* payload = reader.CurrentData();
        const std::size_t payloadSize = reader.Remaining();
        const u8* tail = protocol::ReadPacket(payload, payloadSize, "dbs", &playerId, &mode, &locName);
        if (tail != nullptr) {
            ProcessTeleport(playerId, mode, locName, tail, RemainingPacketBytes(payload, payloadSize, tail));
        }
        break;
    }
    case protocol::DbOpcode::ChangePlayerName: {
        i32 requestId = 0;
        i32 playerId = 0;
        const char* oldName = nullptr;
        const char* newName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddss", &requestId, &playerId, &oldName, &newName) != nullptr) {
            ChangePlayerName(requestId, playerId, oldName, newName);
        }
        break;
    }
    case protocol::DbOpcode::ChangeGuildName: {
        i32 requestId = 0;
        i32 guildId = 0;
        const char* oldName = nullptr;
        const char* newName = nullptr;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddss", &requestId, &guildId, &oldName, &newName) != nullptr) {
            ChangeGuildName(requestId, guildId, oldName, newName);
        }
        break;
    }
    case protocol::DbOpcode::InsertStatistics: {
        i32 knight = 0;
        i32 mage = 0;
        i32 archer = 0;
        i32 totalUser = 0;
        i32 fishTrap = 0;
        i32 privateShop = 0;
        i32 currency = 0;
        if (protocol::ReadPacket(
                reader.CurrentData(),
                reader.Remaining(),
                "ddddddd",
                &knight,
                &mage,
                &archer,
                &totalUser,
                &fishTrap,
                &privateShop,
                &currency)
            != nullptr) {
            InsertStatistics(knight, mage, archer, totalUser, fishTrap, privateShop, currency);
        }
        break;
    }
    case protocol::DbOpcode::UpdatePlayerFaceHair: {
        i32 playerId = 0;
        u8 face = 0;
        u8 hair = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dbb", &playerId, &face, &hair) != nullptr) {
            UpdatePlayerFaceHair(playerId, face, hair);
        }
        break;
    }
    case protocol::DbOpcode::NoopCDBCommand: {
        i32 value1 = 0;
        i32 value2 = 0;
        i32 value3 = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &value1, &value2, &value3) != nullptr) {
            NoopCDBCommand(value1, value2, value3);
        }
        break;
    }
    case protocol::DbOpcode::LoadEventPID: {
        i32 playerId = 0;
        i32 requestId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &playerId, &requestId) != nullptr) {
            LoadEventPID(playerId, requestId);
        }
        break;
    }
    case protocol::DbOpcode::UpdateEventPID: {
        i32 playerId = 0;
        i32 eventId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "dd", &playerId, &eventId) != nullptr) {
            UpdateEventPID(playerId, eventId);
        }
        break;
    }
    case protocol::DbOpcode::RestoreDeletedPlayer: {
        i32 requestId = 0;
        i32 accountId = 0;
        i32 playerId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "ddd", &requestId, &accountId, &playerId) != nullptr) {
            WriteOriginalPacket(kRestoreDeletedPlayerResponseOpcode, "db", requestId, RestoreDeletedPlayer(accountId, playerId));
        }
        break;
    }
    case protocol::DbOpcode::RestoreRestUserItem: {
        i32 playerId = 0;
        if (protocol::ReadPacket(reader.CurrentData(), reader.Remaining(), "d", &playerId) != nullptr) {
            RestoreRestUserItem(playerId);
        }
        break;
    }
    default:
#if defined(_MSC_VER)
        LogErr("Invalid packet Type at CSocket::Process dwEIP(%x,%x)\n",
            reinterpret_cast<unsigned>(_ReturnAddress()),
            0);
#else
        LogErr("Invalid packet Type at CSocket::Process dwEIP(%x,%x)\n", 0, 0);
#endif
        LogPacket(packet->opcode, packet->size, reinterpret_cast<const char*>(packet) + sizeof(protocol::DBPACKET));
        break;
    }
}

void CSocket::DelPlayer(int playerId, int accountId, int requestId)
{
    int result = 0;

    db_.Reset();
    if (db_.Execute("SELECT [UID], [GID] FROM Player WHERE [PID] = %d", playerId) && db_.Fetch()) {
        const int foundAccountId = db_.GetInteger(1);
        const int guildId = db_.GetInteger(2);
        if (foundAccountId == accountId) {
            if (guildId) {
                if (playerId == guildId) {
                    std::vector<int> castleGuildIds;
                    db_.Reset();
                    if (db_.Execute("SELECT [GID] FROM GuildCastle")) {
                        while (db_.Fetch()) {
                            const int castleGuildId = db_.GetInteger(1);
                            if (castleGuildId) castleGuildIds.push_back(castleGuildId);
                        }
                    }

                    for (std::vector<int>::const_iterator it = castleGuildIds.begin(); it != castleGuildIds.end(); ++it) {
                        if (guildId == *it) {
                            result = 3;
                            WriteOriginalPacket(protocol::ToWire(protocol::D2SOpcode::DelPlayer), "db", requestId, result);
                            return;
                        }

                        db_.Reset();
                        if (db_.Execute("SELECT [AID] FROM Guild WHERE [GID] = %d", guildId) && db_.Fetch()) {
                            if (db_.GetInteger(1) == *it) {
                                result = 3;
                                WriteOriginalPacket(protocol::ToWire(protocol::D2SOpcode::DelPlayer), "db", requestId, result);
                                return;
                            }
                        }
                    }

                    db_.Reset();
                    if (db_.Execute("SELECT [GID] FROM GuildWar")) {
                        while (db_.Fetch()) {
                            if (guildId == db_.GetInteger(1)) {
                                result = 3;
                                WriteOriginalPacket(protocol::ToWire(protocol::D2SOpcode::DelPlayer), "db", requestId, result);
                                return;
                            }
                        }
                    }

                    GuildDissolution(guildId, static_cast<int>(std::time(nullptr)) + 259200);
                } else {
                    GuildSeceder(playerId, static_cast<int>(std::time(nullptr)) + 259200);
                }

                WriteOriginalPacket(protocol::ToWire(protocol::D2SOpcode::GuildDeleteNotify), "dd", playerId, guildId);
            }

            db_.Reset();
            if (db_.Execute("UPDATE Player SET [UID] = 0 WHERE [PID] = %d", playerId)) {
                db_.Reset();
                db_.ExecuteInsertUnique("INSERT INTO PlayerDeleted VALUES (%d, %d, GETDATE())", playerId, accountId);
                LogDb(0, 4, playerId, accountId, 0, 0, 0, 0, 0);
                result = 1;
            }

            db_.Reset();
            if (db_.Execute("SELECT COUNT(*) FROM MLM WHERE [PID] = %d AND [Relation] = %d", playerId, 2)
                && db_.Fetch()
                && db_.GetInteger(1) > 0) {
                db_.Reset();
                db_.ExecuteNoData(
                    "DELETE FROM MLM WHERE [PID] IN (SELECT [RPID] FROM MLM WHERE [PID] = %d AND [Relation] = %d) AND [Relation] = %d",
                    playerId,
                    4,
                    1);
                result = 2;
            }

            db_.Reset();
            db_.ExecuteNoData("DELETE FROM MLM WHERE [Relation] <> %d AND ([PID] = %d OR [RPID] = %d)", 0, playerId, playerId);
            db_.Reset();
            db_.ExecuteNoData("DELETE FROM MLMMsg WHERE [PID] = %d", playerId);
        }
    }

    WriteOriginalPacket(protocol::ToWire(protocol::D2SOpcode::DelPlayer), "db", requestId, result);
}

void CSocket::LoadPlayer(int playerId, int loadGuildId, int accountId, int requestId, int guildDetailFlag)
{
    OriginalPacketBuilder packet(protocol::ToWire(protocol::D2SOpcode::LoadPlayer));
    packet.AddI32(requestId);
    const std::size_t resultOffset = packet.AddCount();
    int result = 0;

    db_.Reset();
    if (db_.Execute("SELECT * FROM Player WHERE [PID] = %d", playerId) && db_.Fetch()) {
        const int foundAccountId = db_.GetInteger(1);
        if (foundAccountId == accountId) {
            const int admin = db_.GetInteger(3);
            packet.AddU8(admin);
            if (admin != 1) {
                packet.AddString(db_.GetString(4));
                packet.AddU8(db_.GetInteger(5));
                packet.AddU8(db_.GetInteger(6));
                packet.AddU8(db_.GetInteger(7));
                packet.AddU16(db_.GetInteger(8));
                packet.AddI64(db_.GetInt64(9));
                const int guildId = db_.GetInteger(10);
                packet.AddI32(guildId);
                packet.AddU8(db_.GetInteger(11));
                packet.AddU8(db_.GetInteger(12));
                packet.AddU8(db_.GetInteger(13));
                packet.AddU8(db_.GetInteger(14));
                packet.AddU8(db_.GetInteger(15));
                packet.AddU8(db_.GetInteger(16));
                packet.AddU16(db_.GetInteger(17));
                packet.AddU16(db_.GetInteger(18));
                packet.AddU16(db_.GetInteger(19));
                packet.AddU16(db_.GetInteger(20));
                packet.AddU8(db_.GetInteger(21));
                packet.AddU8(db_.GetInteger(22));
                packet.AddI32(db_.GetInteger(23));
                packet.AddI32(db_.GetInteger(24));
                packet.AddI32(db_.GetInteger(25));
                packet.AddU8(db_.GetInteger(26));
                packet.AddU8(db_.GetInteger(27));
                packet.AddU8(db_.GetInteger(28));
                packet.AddI32(db_.GetInteger(29));

                if (!config::CDBConfig::s_nEvent) {
                    db_.Reset();
                    if (!db_.Execute("SELECT [Index] FROM Skill WHERE [PID] = %d AND [Index] = 62", playerId) || !db_.Fetch()) {
                        db_.Reset();
                        db_.Execute("INSERT INTO Skill VALUES(%d, 62, 1)", playerId);
                    }
                }

                const std::size_t skillCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT TOP 84 [Index], [Level] FROM Skill WHERE [PID] = %d", playerId)) {
                    while (db_.Fetch()) {
                        packet.AddU8(db_.GetInteger(1));
                        packet.AddU8(db_.GetInteger(2));
                        packet.IncrementCount(skillCount);
                    }
                }

                const std::size_t inventoryCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT TOP %d * FROM Item WHERE [PID] = %d AND ( [Info] & %d) = 0", 72, playerId, 16)) {
                    while (db_.Fetch()) {
                        AppendItemRow(db_, packet);
                        packet.IncrementCount(inventoryCount);
                    }
                }

                const std::size_t storageCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT TOP %d * FROM Item WHERE [PID] = %d AND ( [Info] & %d) <> 0", 100, accountId, 16)) {
                    while (db_.Fetch()) {
                        AppendItemRow(db_, packet);
                        packet.IncrementCount(storageCount);
                    }
                }

                const std::size_t questCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT * FROM Quest WHERE [PID] = %d", playerId)) {
                    while (db_.Fetch()) {
                        packet.AddU16(db_.GetInteger(2));
                        packet.AddU8(db_.GetInteger(3));
                        packet.AddU8(db_.GetInteger(4));
                        packet.IncrementCount(questCount);
                    }
                }

                if ((config::CDBConfig::s_nSystem & 4) != 0) {
                    const std::size_t eventCount = packet.AddCount();
                    db_.Reset();
                    if (db_.Execute("SELECT [Type], [nF1] FROM Event WHERE [PID] = %d", playerId)) {
                        while (db_.Fetch()) {
                            packet.AddU8(db_.GetInteger(1));
                            packet.AddI32(db_.GetInteger(2));
                            packet.IncrementCount(eventCount);
                        }
                    }
                }

                const std::size_t mlmCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT [Relation], [Name], [RPID], [RUID], [Class], [Level] FROM MLM WHERE [PID] = %d ORDER BY [Relation]", playerId)) {
                    while (db_.Fetch()) {
                        packet.AddU8(db_.GetInteger(1));
                        packet.AddString(db_.GetString(2));
                        packet.AddI32(db_.GetInteger(3));
                        packet.AddI32(db_.GetInteger(4));
                        packet.AddU8(db_.GetInteger(5));
                        packet.AddU8(db_.GetInteger(6));
                        packet.IncrementCount(mlmCount);
                    }
                }

                const std::size_t buffCount = packet.AddCount();
                db_.Reset();
                if (db_.Execute("SELECT [Type],[Remain] FROM BuffRemain WHERE [PID] = %d", playerId)) {
                    while (db_.Fetch()) {
                        packet.AddU8(db_.GetInteger(1));
                        packet.AddI32(db_.GetInteger(2));
                        packet.IncrementCount(buffCount);
                    }
                }

                packet.AddI32(loadGuildId);
                if (loadGuildId) {
                    if (guildId != loadGuildId) {
                        LogErr("CSocket::LoadPlayer() Load Guild Error (Load GID %d) (Curr. GID %d)", loadGuildId, guildId);
                        result = 2;
                    } else {
                        AppendGuildInfo(db_, packet, guildId, guildDetailFlag);
                        result = 1;
                    }
                } else {
                    result = 1;
                }
            }
        }
    }

    packet.SetU8(resultOffset, static_cast<u8>(result));
    const std::vector<u8>& bytes = packet.Bytes();
    CIOSocket::Write(bytes.data(), bytes.size());
}

void CSocket::DeleteItem(int itemId, int logId1, int logValue1, int logValue2, int logType, int logValue3, int logValue4, int logId2)
{
    if (itemService_.DeleteItem(itemId)) {
        LogDb(1, logType, logId1, logId2, itemId, logValue1, logValue2, logValue3, logValue4);
    }
}

void CSocket::PutOnItem(int itemId)
{
    // F5 413F71..413F9E owns the statement for this operation.
    database::CDB operationDb;
    services::ItemService operationItems(operationDb);
    operationItems.PutOnItem(itemId);
}

void CSocket::PutOffItem(int itemId)
{
    // F5 413FE1..41400E owns the statement for this operation.
    database::CDB operationDb;
    services::ItemService operationItems(operationDb);
    operationItems.PutOffItem(itemId);
}

void CSocket::InsertItem(int itemId, int index, int prefix, int info, int number, int maxEnd, int setGem, int playerId, int logType)
{
    const std::lock_guard<std::mutex> guard(itemIdMutex);
    const i64 distance = static_cast<i64>(itemId) - s_lastInsertedItemId_;
    if (itemId && distance >= -1000 && distance <= 1000) {
        s_lastInsertedItemId_ = itemId;
        // F5 41408F..4140FE keeps the insertion lease through its audit.
        database::CDB operationDb;
        services::ItemService operationItems(operationDb);
        operationItems.InsertItem(playerId, itemId, index, prefix, info, number, maxEnd, setGem);
        LogDb(2, logType, playerId, 0, itemId, index, number, 0, 0);
    } else {
        LogErr("CSocket::InsertItem() Invalid IID(%X)", itemId);
    }
}

void CSocket::UpdateItemPID(int itemId, int oldPlayerId, int newPlayerId, int index, int number, int logType)
{
    // Main still sends the ordinary claim's owner frame. The paired DB30/8
    // can run first on another queue and owns the transactional write and audit.
    if (logType == kMailAttachmentClaimReason && itemId > 0 && oldPlayerId > 0 &&
        oldPlayerId == newPlayerId && number == 1) return;

    itemService_.UpdateItemPID(itemId, oldPlayerId, newPlayerId, logType);
    LogDb(3, logType, oldPlayerId, newPlayerId, itemId, index, number, 0, 0);
}

void CSocket::UpdateItemNum(int itemId, int playerId, int index, int number, int logType)
{
    itemService_.UpdateItemNum(itemId, number);
    if (logType != 9 && logType != 41 && ((logType != 25 && logType != 12 && logType != 11) || std::abs(number) >= 1000)) {
        LogDb(4, logType, playerId, 0, itemId, index, number, 0, 0);
    }
}

void CSocket::InsertSkill(int playerId, int skillIndex, int skillPoint)
{
    skillService_.InsertSkill(playerId, skillIndex, skillPoint, [&](services::SkillService::AuditStage stage) {
        if (stage == services::SkillService::AuditStage::Skill) {
            LogDb(0, 14, playerId, 0, 0, skillIndex, 1, 0, 0);
        } else {
            LogDb(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0);
        }
    });
}

void CSocket::SkillUp(int playerId, int skillIndex, int skillLevel, int skillPoint)
{
    skillService_.SkillUp(playerId, skillIndex, skillLevel, skillPoint, [&](services::SkillService::AuditStage stage) {
        if (stage == services::SkillService::AuditStage::Skill) {
            LogDb(0, 14, playerId, 0, 0, skillIndex, skillLevel, 0, 0);
        } else {
            LogDb(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0);
        }
    });
}

void CSocket::PutInStorage(int itemId, int playerId, int accountId, int updateType, int number)
{
    itemService_.PutInStorage(itemId, accountId, updateType, number);
    LogDb(5, 15, playerId, accountId, itemId, 0, 0, number, updateType);
}

void CSocket::PutOutStorage(int itemId, int playerId, int updateType, int number)
{
    itemService_.PutOutStorage(itemId, playerId, updateType, number);
    LogDb(6, 15, playerId, 0, itemId, 0, 0, -number, updateType);
}

void CSocket::ProcessStorageStackTransfer(const protocol::DBPACKET& first, const protocol::DBPACKET& second)
{
    using Write = protocol::StorageStackWrite;
    protocol::StorageStackTransfer transfer;
    if (!protocol::ReadStorageStackTransfer(protocol::ReadStorageStackFrame(first), second, transfer)) return;

    const auto& destination = transfer.Destination();
    const bool inserts = destination.write == Write::InsertInventory || destination.write == Write::InsertStorage;
    std::unique_lock<std::mutex> iidLock(itemIdMutex, std::defer_lock);
    if (inserts) {
        iidLock.lock();
        const i64 distance = static_cast<i64>(destination.itemId) - s_lastInsertedItemId_;
        if (distance < -1000 || distance > 1000) return;
    }

    if (!itemService_.TransferStorageStack(transfer, config::CDBConfig::s_nCountry == 2)) return;
    if (inserts) s_lastInsertedItemId_ = destination.itemId;
    LogStorageStackFrame(transfer.first);
    LogStorageStackFrame(transfer.second);
}

void CSocket::LogStorageStackFrame(const protocol::StorageStackFrame& frame)
{
    using Write = protocol::StorageStackWrite;
    constexpr int reason = protocol::storageItemReason;
    switch (frame.write) {
    case Write::CreditStorage:
        LogDb(5, reason, frame.ownerId, frame.accountId, frame.itemId, 0, 0, frame.amount, 1);
        break;
    case Write::DecreaseStorage:
    case Write::EraseStorage:
        LogDb(6, reason, frame.ownerId, 0, frame.itemId, 0, 0, -frame.amount,
            frame.write == Write::DecreaseStorage ? 1 : 2);
        break;
    case Write::CreditInventory:
    case Write::DecreaseInventory:
        LogDb(4, reason, frame.ownerId, 0, frame.itemId, frame.index,
            frame.write == Write::CreditInventory ? frame.amount : -frame.amount, 0, 0);
        break;
    case Write::EraseInventory:
        LogDb(1, reason, frame.ownerId, 0, frame.itemId, frame.index, frame.amount, frame.version << 8, 0);
        break;
    case Write::InsertInventory:
    case Write::InsertStorage:
        LogDb(2, reason, frame.ownerId, 0, frame.itemId, frame.index, frame.amount, 0, 0);
        break;
    case Write::None:
        break;
    }
}

void CSocket::InsertQuestFlag(int playerId, int quest, int flag, int clear)
{
    questService_.InsertQuestFlag(playerId, quest, flag, clear);
    LogDb(7, 16, playerId, 0, 0, quest, flag, clear, 0);
}

void CSocket::UpdateQuestFlag(int playerId, int quest, int flag, int clear)
{
    questService_.UpdateQuestFlag(playerId, quest, flag, clear);
    LogDb(7, 16, playerId, 0, 0, quest, flag, clear, 0);
}

void CSocket::SaveSpecialty(int playerId, int specialty)
{
    playerService_.SaveSpecialty(playerId, specialty, [&] {
        LogDb(0, 17, playerId, 0, 0, specialty, 0, 0, 0);
    });
}

void CSocket::UpdateProperty(int playerId, int propertyType, const void* payload, std::size_t payloadSize)
{
    const u8* cursor = static_cast<const u8*>(payload);
    std::size_t remaining = payloadSize;
    int currentType = propertyType;

    while (true) {
        int value = 0;
        if (currentType >= 0 && currentType <= 4) {
            u8 raw = 0;
            const u8* next = protocol::ReadPacket(cursor, remaining, "b", &raw);
            if (next == nullptr) return;
            remaining = RemainingPacketBytes(cursor, remaining, next);
            cursor = next;
            value = raw;
        } else if (currentType == 23 || currentType == 24 || currentType == 30) {
            u16 raw = 0;
            const u8* next = protocol::ReadPacket(cursor, remaining, "w", &raw);
            if (next == nullptr) return;
            remaining = RemainingPacketBytes(cursor, remaining, next);
            cursor = next;
            value = raw;
        } else {
            return;
        }

        playerService_.UpdateProperty(playerId, currentType, value);
        LogDb(0, 18, playerId, 0, 0, currentType, value, 0, 0);

        if (currentType != 23) return;

        u8 nextType = 0;
        const u8* next = protocol::ReadPacket(cursor, remaining, "b", &nextType);
        if (next == nullptr) return;
        remaining = RemainingPacketBytes(cursor, remaining, next);
        cursor = next;
        currentType = nextType;
    }
}

void CSocket::UpdateItemXValue(int itemId, int playerId, int propertyType, int xValue, int clearInfoFlag)
{
    database::CDB itemDb;
    services::ItemService itemService(itemDb);
    switch (propertyType) {
    case 9:
    case 10:
    case 15:
    case 27:
    case 28:
        break;
    default:
        return;
    }

    itemService.UpdateItemXValue(itemId, propertyType, xValue);
    LogDb(9, 21, playerId, 0, itemId, propertyType, xValue, 0, 0);
    if (clearInfoFlag) {
        u8 reason = static_cast<u8>(propertyType);
        UpdateItemInfo(itemId, playerId, 64, 0, &reason, sizeof(reason));
    }
}

void CSocket::UpdateItemCurEnd(int itemId, int playerId, int curEnd)
{
    database::CDB itemDb;
    services::ItemService itemService(itemDb);
    itemService.UpdateItemCurEnd(itemId, curEnd);
    LogDb(9, 23, playerId, 0, itemId, curEnd, 0, 0, 0);
}

void CSocket::UpdateItemPrefix(int itemId, int playerId, int newPrefix, int clearInfoFlag)
{
    database::CDB itemDb;
    services::ItemService itemService(itemDb);
    itemService.UpdateItemPrefix(itemId, newPrefix);
    LogDb(9, 27, playerId, 0, itemId, newPrefix, 0, 0, 0);
    if (clearInfoFlag) {
        u8 reason = 255;
        UpdateItemInfo(itemId, playerId, 64, 0, &reason, sizeof(reason));
    }
}

void CSocket::UpdateTransformItem(int itemId, int playerId, int exp, int level, int levelUp)
{
    // The original constructs a stack-local CDB for each Data20 invocation.
    database::CDB itemDb;
    services::ItemService operationItems(itemDb);
    operationItems.UpdateTransformItem(itemId, exp, level, levelUp);
    if (levelUp) {
        LogDb(10, 29, playerId, 0, itemId, exp, level, 0, 0);
    }
}

void CSocket::UpdateItemInfo(int itemId, int playerId, int info, int setFlag, const void* payload, std::size_t payloadSize)
{
    database::CDB itemDb;
    if (setFlag) {
        u16 unkWord = 0;
        i32 value3 = 0;
        i32 value4 = 0;
        u8 protect = 0;
        if (protocol::ReadPacket(payload, payloadSize, "wddb", &unkWord, &value3, &value4, &protect) == nullptr) {
            LogErr("CSocket::UpdateItemInfo() packet tail read failed (PID:%d, IID:%d, Info:%d)", playerId, itemId, info);
            return;
        }

        itemDb.Execute("UPDATE Item SET [Info] = [Info] | %d WHERE [IID] = %d", info, itemId);
        if (((info & 0x40) == 0 || !protect) && (info & 0x7FF00) == 0) {
            LogErr("CSocket::UpdateItemInfo() Protect Number Error (PID:%d, IID:%d, Info:%d)", playerId, itemId, info);
        }
        if ((info & 0x40) != 0) {
            itemDb.Reset();
            itemDb.Execute("UPDATE Item SET [Protect] = %d WHERE [IID] = %d", protect, itemId);
        }
        LogDb(9, 44, playerId, 1, itemId, info, unkWord, value3, value4);
    } else {
        u8 reason = 0;
        if (protocol::ReadPacket(payload, payloadSize, "b", &reason) == nullptr) {
            LogErr("CSocket::UpdateItemInfo() clear packet tail read failed (PID:%d, IID:%d, Info:%d)", playerId, itemId, info);
            return;
        }

        itemDb.Execute("UPDATE Item SET [Info] = [Info] & %d WHERE [IID] = %d", ~info, itemId);
        LogDb(9, 44, playerId, 0, itemId, info, reason, 0, 0);
    }
}

void CSocket::SkillRedistribute(int playerId, int skillIndex, int skillLevel, int skillPoint)
{
    skillService_.SkillRedistribute(playerId, skillIndex, skillLevel, skillPoint, [&](services::SkillService::AuditStage stage) {
        if (stage == services::SkillService::AuditStage::Skill) {
            LogDb(0, 30, playerId, 0, 0, skillIndex, skillLevel, 0, 0);
        } else {
            LogDb(0, 18, playerId, 0, 0, 24, skillPoint, 0, 0);
        }
    });
}

void CSocket::GuildAllianceCreate(int allianceId, int date)
{
    guildService_.GuildAllianceCreate(allianceId, date);
    LogDb(11, 33, allianceId, 0, 0, date, 0, 0, 0);
}

void CSocket::GuildAllianceJoin(int allianceId, int guildId, int slot)
{
    if (guildService_.GuildAllianceJoin(allianceId, guildId, slot)) {
        LogDb(11, 34, allianceId, guildId, 0, slot, 0, 0, 0);
    } else {
        LogErr("CSocket::AllianceJoin() alliance count error (aid:%d,gid=%d,count:%d)", allianceId, guildId, slot);
    }
}

void CSocket::SaveBuffRemain(int playerId, int type, int remain, int updateType)
{
    buffService_.SaveBuffRemain(playerId, type, remain, updateType);
}

void CSocket::GuildAllianceDelete(int allianceId)
{
    guildService_.GuildAllianceDelete(allianceId);
    LogDb(11, 35, allianceId, 0, 0, 0, 0, 0, 0);
}

void CSocket::GuildCastleSetTax(int castleId, int tax)
{
    guildService_.GuildCastleSetTax(castleId, tax);
}

void CSocket::UpdateItemUpgrade(int itemId, int playerId, int valueType, int value)
{
    // F5 414FA1..415045 keeps this operation's statement alive through its audit.
    database::CDB operationDb;
    services::ItemService operationItems(operationDb);
    if (valueType == 1) {
        operationItems.UpdateItemUpgrade(itemId, valueType, value);
        LogDb(13, 46, playerId, 0, itemId, 1, value, 0, 0);
    } else if (valueType == 2) {
        operationItems.UpdateItemUpgrade(itemId, valueType, value);
        LogDb(13, 47, playerId, 0, itemId, 2, value, 0, 0);
    }
}

void CSocket::ProcessFriend(int mode, int playerId, const void* payload, std::size_t payloadSize)
{
    switch (mode) {
    case 0: {
        i32 friendPlayerId = 0;
        const char* friendName = nullptr;
        if (protocol::ReadPacket(payload, payloadSize, "ds", &friendPlayerId, &friendName) != nullptr) {
            friendService_.AddFriend(playerId, friendPlayerId, friendName);
        }
        break;
    }
    case 1: {
        u8 count = 0;
        const u8* cursor = protocol::ReadPacket(payload, payloadSize, "b", &count);
        if (cursor == nullptr) return;
        std::size_t remaining = RemainingPacketBytes(payload, payloadSize, cursor);
        for (int index = 0; index < count; ++index) {
            i32 friendPlayerId = 0;
            const u8* next = protocol::ReadPacket(cursor, remaining, "d", &friendPlayerId);
            if (next == nullptr) return;
            friendService_.DeleteFriend(playerId, friendPlayerId);
            remaining = RemainingPacketBytes(cursor, remaining, next);
            cursor = next;
        }
        break;
    }
    case 2: {
        const char* name = nullptr;
        if (protocol::ReadPacket(payload, payloadSize, "s", &name) != nullptr) {
            const int foundPlayerId = friendService_.FindActivePlayerIdByName(name);
            WriteOriginalPacket(kProcessFriendResponseOpcode, "dbds", playerId, 2, foundPlayerId, name);
        }
        break;
    }
    case 3: {
        const std::vector<services::FriendEntry> entries = friendService_.ListFriends(playerId, 30);
        if (entries.empty()) return;

        OriginalPacketBuilder packet(kProcessFriendResponseOpcode);
        packet.AddI32(playerId);
        packet.AddU8(3);
        packet.AddU8(static_cast<int>(entries.size()));
        for (std::vector<services::FriendEntry>::const_iterator it = entries.begin(); it != entries.end(); ++it) {
            packet.AddI32(it->playerId);
            packet.AddString(it->name);
        }
        const std::vector<u8>& bytes = packet.Bytes();
        CIOSocket::Write(bytes.data(), bytes.size());
        break;
    }
    default:
        break;
    }
}

void CSocket::MailUpdate(int playerId, int mode, const void* payload, std::size_t payloadSize)
{
    switch (mode) {
    case mail_mode_from_main::send: {
        u8 priority = 0;
        u8 mailType = 0;
        const char* senderName = nullptr;
        const char* recipientName = nullptr;
        i32 itemId = 0;
        u8 itemVersion = 0;
        u16 itemIndex = 0;
        u8 itemPrefix = 0;
        i32 itemNumber = 0;
        i32 pay = 0;
        const char* message = nullptr;
        const u8* messageTail = protocol::ReadPacket(
                payload,
                payloadSize,
                "bbssdbwbdd",
                &priority,
                &mailType,
                &senderName,
                &recipientName,
                &itemId,
                &itemVersion,
                &itemIndex,
                &itemPrefix,
                &itemNumber,
                &pay);
        if (messageTail == nullptr) {
            LogErr("MailUpdate mode 0 packet read failed (PID:%d)", playerId);
            return;
        }
        const auto* end = protocol::ReadPacket(messageTail, RemainingPacketBytes(payload, payloadSize, messageTail), "s", &message);
        if (end == nullptr) {
            LogErr("MailUpdate mode 0 message read failed (PID:%d)", playerId);
            return;
        }

        if (mailType == services::claimProceedsCategory) {
            const bool validForm = (itemId == 0 && itemIndex == services::claimProceedsIndex) ||
                                   (itemId > 0 && itemIndex == 0);
            if (validForm && priority == 0 && itemVersion == 0 && itemPrefix == 0 && itemNumber > 0 &&
                pay == 0 && message[0] == '\0' && RemainingPacketBytes(payload, payloadSize, end) == 0) {
                mailAttachments_.StageProceeds(playerId, senderName, recipientName, itemId, itemIndex, itemNumber);
            } else {
                mailAttachments_.DiscardWrites(playerId);
            }
            break;
        }

        const bool scopedAttachment = mailType == kAttachedMailCategory && itemId > 0 && itemNumber > 0 && pay >= 0;
        // Category 1's stage and settlement share a sender queue, including the legacy variants.
        const bool canStage = mailType != kAttachedMailCategory || mailSend_.CanStageAttachment(playerId);
        if (mailType == kPlainMailCategory || scopedAttachment || !canStage) {
            if (RemainingPacketBytes(payload, payloadSize, end) != 0) return;
            if (mailType == kPlainMailCategory && (itemId != 0 || itemVersion != 0 || itemIndex != 0 ||
                                                   itemPrefix != 0 || itemNumber != 0 || pay != 0)) return;

            const auto offer = canStage ? mailSend_.Stage(playerId, priority, senderName, recipientName, message,
                                                          {itemId, itemVersion, itemPrefix, itemIndex, itemNumber, pay})
                                        : services::MailSendOffer{services::MailSendResult::InsertFailed, 0, 0};
            if (offer.result == services::MailSendResult::InsertFailed) {
                LogErr("CSocket::MAILProcess():MAIL_D_SEND:  not get mid  mailInfo(%d %s %s %d %d %d)",
                       mailType, senderName, recipientName, itemId, itemIndex, itemNumber);
            }
            WriteOriginalPacket(kMailResponseOpcode, "dbdbbdsdbwbdd", playerId, kMailSendResultMode, offer.mailId,
                                mailType, static_cast<u8>(offer.result), offer.recipientId, recipientName, itemId,
                                itemVersion, itemIndex, itemPrefix, itemNumber, pay);
            break;
        }

        int result = 2;
        int recipientPlayerId = 0;
        int mailId = 0;
        db_.Reset();
        if (db_.Execute(" SELECT [PID] FROM Player WHERE [Name] = '%s'", recipientName) && db_.Fetch()) {
            recipientPlayerId = db_.GetInteger(1);
            result = 0;

            int liveMailCount = 0;
            if (mailType != 4) {
                db_.Reset();
                const int now = static_cast<int>(std::time(nullptr));
                if (db_.Execute(" SELECT COUNT(*) FROM Mail WHERE [RPID] = %d AND [TimetE] > %d", recipientPlayerId, now) && db_.Fetch()) {
                    liveMailCount = db_.GetInteger(1);
                }
            }

            if (liveMailCount >= 100) {
                result = 1;
            } else {
                int status = 2;
                const int timeStart = static_cast<int>(std::time(nullptr));
                int timeEnd = timeStart;
                switch (mailType) {
                case 0:
                case 4:
                    timeEnd += 2592000;
                    break;
                case 1:
                    timeEnd += pay != 0 ? 3600 : 172800;
                    break;
                default:
                    break;
                }

                SQLLEN messageLength = static_cast<SQLLEN>(std::strlen(message));
                db_.Reset();
                db_.BindParam(
                    1,
                    SQL_PARAM_INPUT,
                    SQL_C_BINARY,
                    SQL_VARBINARY,
                    0x200,
                    0,
                    const_cast<char*>(message),
                    512,
                    &messageLength);
                db_.Execute(
                    "INSERT INTO Mail ([TimetS], [TimetE], [Priority], [Type], [Status], [SPID], [SName], [RPID], [RName], [IID], [Ver], [Index], [Prefix], [Num], [Pay], [Msg])VALUES ( %d, %d, %d, %d, %d, %d, '%s', %d, '%s', %d, %d, %d, %d, %d, %d, ?)",
                    timeStart,
                    timeEnd,
                    priority,
                    mailType,
                    status,
                    playerId,
                    senderName,
                    recipientPlayerId,
                    recipientName,
                    itemIndex == 0 ? itemId : 0,
                    itemVersion,
                    itemIndex,
                    itemPrefix,
                    itemNumber,
                    pay);

                db_.Reset();
                if (db_.Execute("SELECT @@IDENTITY") && db_.Fetch()) {
                    mailId = db_.GetInteger(1);
                    result = 0;
                }
                if (!mailId) {
                    LogErr("CSocket::MAILProcess():MAIL_D_SEND:  not get mid  mailInfo(%d %s %s %d %d %d)",
                        mailType,
                        senderName,
                        recipientName,
                        itemId,
                        itemIndex,
                        itemNumber);
                    result = 5;
                }
            }
        }

        if (mailType == kAttachedMailCategory && result == 0 && mailId > 0) {
            mailSend_.TrackLegacyAttachment(playerId, mailId, itemId);
        }
        WriteOriginalPacket(kMailResponseOpcode, "dbdbbdsdbwbdd", playerId, kMailSendResultMode, mailId, mailType,
                            result, recipientPlayerId, recipientName, itemId, itemVersion, itemIndex, itemPrefix,
                            itemNumber, pay);
        break;
    }
    case mail_mode_from_main::settleSend: {
        i32 mailId = 0;
        u8 deleteFlag = 0;
        const auto* tail = protocol::ReadPacket(payload, payloadSize, "db", &mailId, &deleteFlag);
        const auto tailSize = RemainingPacketBytes(payload, payloadSize, tail);
        services::MailSendWrites writes = {};
        if (tail != nullptr && tailSize == 0 && deleteFlag == kMailSendAbortNoPlayer) {
            mailSend_.Settle(playerId, mailId, 0, {}, true, writes);
            mailSend_.RetireLegacyAttachment(playerId, mailId);
            break;
        }

        u8 logType = 0;
        i32 targetPlayerId = 0;
        i32 itemId = 0;
        u16 itemIndex = 0;
        i32 itemNumber = 0;
        i32 pay = 0;
        const auto* end = protocol::ReadPacket(tail, tailSize, "bddwdd", &logType, &targetPlayerId, &itemId,
                                               &itemIndex, &itemNumber, &pay);
        if (end == nullptr) {
            LogErr("MailUpdate mode 1 packet read failed (PID:%d)", playerId);
            return;
        }

        const bool legacyAttachment = logType == kAttachedMailCategory && mailSend_.RetireLegacyAttachment(playerId, mailId);
        const bool scopedAttachment = logType == kAttachedMailCategory && !legacyAttachment && itemId > 0 && itemNumber > 0 && pay >= 0;
        if (logType == kPlainMailCategory || scopedAttachment) {
            const bool validFlag = deleteFlag == 0 || deleteFlag == kMailSendAbortInsufficient ||
                deleteFlag == kMailSendAbortWriteFailure || (scopedAttachment && deleteFlag == kMailSendAbortMissingItem);
            if (RemainingPacketBytes(tail, tailSize, end) != 0 || targetPlayerId <= 0 || !validFlag ||
                (!scopedAttachment && (itemId != 0 || itemIndex != 0 || itemNumber != 0 || pay != 0))) {
                mailSend_.DiscardWrites(playerId);
                return;
            }

            const services::MailSendAttachment terms = {itemId, 0, 0, itemIndex, itemNumber, pay};
            if (!mailSend_.Settle(playerId, mailId, targetPlayerId, terms, deleteFlag != 0, writes)) break;
            if (scopedAttachment) {
                const auto& source = writes.source;
                LogDb(source.split ? 4 : 3, services::mailDetachReason, playerId, 0, source.itemId, source.index,
                      source.number, 0, 0);
            }
            const auto& debit = writes.debit;
            const int reason = services::mailPostageReason;
            const i32 fee = debit.amount;
            if (debit.exhaustsItem) {
                LogDb(1, reason, playerId, 0, debit.itemId, debit.index, fee, 0, 0);
            } else {
                LogDb(4, reason, playerId, 0, debit.itemId, debit.index, -fee, 0, 0);
            }
            LogDb(14, 48, playerId, targetPlayerId, itemId, logType, itemIndex, itemNumber, pay);
            break;
        }

        if (logType == kAttachedMailCategory) {
            mailSend_.DiscardWrites(playerId);
        }
        db_.Reset();
        if (deleteFlag) {
            db_.Execute("DELETE Mail WHERE [MID] = %d AND [Type] <> 0 "
                        "AND ([Type] <> 1 OR ([SPID] = %d AND %d = 1))", mailId, playerId, legacyAttachment);
        } else if (db_.ExecuteNoData(
                       "UPDATE Mail SET [Status] = %d, [IID] = %d, [Index] = %d WHERE [MID] = %d AND [Type] <> 0 "
                       "AND ([Type] <> 1 OR ([SPID] = %d AND %d = 1))",
                       0, itemIndex == 0 ? itemId : 0, itemIndex, mailId, playerId, legacyAttachment)) {
            LogDb(14, 48, playerId, targetPlayerId, itemId, logType, itemIndex, itemNumber, pay);
        }
        break;
    }
    case 2: {
        // The original uses the MailUpdate-local CDB constructed at 0x4157C2.
        database::CDB mailDb;
        const int now = static_cast<int>(std::time(nullptr));
        mailDb.ExecuteNoData(
            "UPDATE Mail SET [Type] = %d, [Status] = %d, [SPID] = [RPID], [SName] = [RName], [RPID] = [SPID], [RName] = [SName], [TimetE] = %d, [Pay] = %d WHERE ([SPID] = %d OR [RPID] = %d) AND [Type] = %d AND [TimetE] <= %d AND [Status] IN( %d, %d)",
            2,
            0,
            0x7fffffff,
            0,
            playerId,
            playerId,
            1,
            now,
            0,
            1);

        OriginalPacketBuilder packet(kMailResponseOpcode);
        packet.AddI32(playerId);
        packet.AddU8(3);
        const std::size_t countOffset = packet.AddCount();
        int count = 0;

        mailDb.Reset();
        if (mailDb.Execute(
                "SELECT TOP %d [MID], [Priority], [Type], [Status], [SPID], [SName], [RPID], [RName], [TimetS], [TimetE], [IID] , [Ver], [Index], [Prefix], [Num], [Pay] FROM Mail WHERE [RPID] = %d AND [TimetE] > %d AND [Status] IN( %d, %d)",
                50,
                playerId,
                now,
                0,
                1)) {
            while (mailDb.Fetch()) {
                packet.AddI32(mailDb.GetInteger(1));
                packet.AddU8(mailDb.GetInteger(2));
                packet.AddU8(mailDb.GetInteger(3));
                packet.AddU8(mailDb.GetInteger(4));
                packet.AddI32(mailDb.GetInteger(5));
                packet.AddString(mailDb.GetString(6));
                packet.AddI32(mailDb.GetInteger(7));
                packet.AddString(mailDb.GetString(8));
                packet.AddI32(mailDb.GetInteger(9));
                packet.AddI32(mailDb.GetInteger(10));
                packet.AddI32(mailDb.GetInteger(11));
                packet.AddU8(mailDb.GetInteger(12));
                packet.AddU16(mailDb.GetInteger(13));
                packet.AddU8(mailDb.GetInteger(14));
                packet.AddI32(mailDb.GetInteger(15));
                packet.AddI32(mailDb.GetInteger(16));
                ++count;
            }
        }

        if (count) {
            packet.SetU8(countOffset, static_cast<u8>(count));
            const std::vector<u8>& bytes = packet.Bytes();
            CIOSocket::Write(bytes.data(), bytes.size());
        }
        break;
    }
    case 3: {
        i32 mailId = 0;
        if (payloadSize != sizeof(mailId) || protocol::ReadPacket(payload, payloadSize, "d", &mailId) == nullptr) return;
        // The original executes this return on the MailUpdate-local CDB at 0x415FE7.
        database::CDB mailDb;
        mailDb.ExecuteNoData(
            "UPDATE Mail SET [Type] = %d, [Status] = %d, [SPID] = [RPID], [SName] = [RName] , [RPID] = [SPID], [RName] = [SName], [TimetE] = %d, [Pay] = %d WHERE [MID] = %d AND [RPID] = %d AND [Type] = %d AND [Status] IN( %d, %d)",
            2,
            0,
            0x7fffffff,
            0,
            mailId,
            playerId,
            1,
            0,
            1);
        break;
    }
    case 4: {
        i32 mailId = 0;
        u8 mailType = 0;
        i32 itemId = 0;
        const auto* end = protocol::ReadPacket(payload, payloadSize, "dbd", &mailId, &mailType, &itemId);
        if (end == nullptr || RemainingPacketBytes(payload, payloadSize, end) != 0) return;
        if (playerId <= 0 || mailId <= 0 || mailType > 4 || itemId < 0) {
            WriteOriginalPacket(kMailResponseOpcode, "dbdb", playerId, 5, mailId, 2);
            break;
        }

        const int now = static_cast<int>(std::time(nullptr));
        u8 message[512] = {};
        SQLLEN messageLength = 0;
        // Keep the original operation-local statement (0x4157C2). The exact
        // recipient and attachment also guard the read-state update.
        database::CDB mailDb;
        if (mailType == 2 || mailType == 3) {
            mailDb.ExecuteNoData(
                "UPDATE m SET [Status] = 1 FROM Mail AS m "
                "WHERE m.[MID] = %d AND m.[RPID] = %d AND m.[Type] = %d AND m.[IID] = %d AND m.[Status] = 0 "
                "AND (m.[IID] = 0 OR EXISTS (SELECT 1 FROM Item AS i WHERE i.[IID] = m.[IID]))",
                mailId, playerId, mailType, itemId);
        } else {
            mailDb.ExecuteNoData(
                "UPDATE m SET [Status] = 1, [TimetE] = %d FROM Mail AS m "
                "WHERE m.[MID] = %d AND m.[RPID] = %d AND m.[Type] = %d AND m.[IID] = %d AND m.[Status] = 0 "
                "AND (m.[IID] = 0 OR EXISTS (SELECT 1 FROM Item AS i WHERE i.[IID] = m.[IID]))",
                now + 3600, mailId, playerId, mailType, itemId);
        }

        mailDb.Reset();
        mailDb.BindCol(SQL_C_BINARY, message, sizeof(message), &messageLength);
        // ExecuteNoData also returns false when no rows changed. The readback
        // requires a recorded read but still detects an absent attachment for
        // the original quiet result.
        const bool hasBody = itemId == 0
            ? mailDb.Execute(
                "SELECT [Msg] FROM Mail WHERE [MID] = %d AND [RPID] = %d AND [Type] = %d "
                "AND [IID] = 0 AND [Status] = 1",
                mailId, playerId, mailType)
            : mailDb.Execute(
                "SELECT m.[Msg], i.[IID], i.[Index], i.[Prefix], i.[Info], i.[Num], i.[MaxEnd], i.[CurEnd], "
                "i.[SetGem], i.[XAttack], i.[XMagic], i.[XDefense], i.[XHit], i.[XDodge], i.[Protect], i.* "
                "FROM Mail AS m LEFT JOIN Item AS i ON i.[IID] = m.[IID] "
                "WHERE m.[MID] = %d AND m.[RPID] = %d AND m.[Type] = %d AND m.[IID] = %d "
                "AND (m.[Status] = 1 OR (m.[Status] = 0 AND i.[IID] IS NULL))",
                mailId, playerId, mailType, itemId);
        if (!hasBody || !mailDb.Fetch()) {
            WriteOriginalPacket(kMailResponseOpcode, "dbdb", playerId, 5, mailId, 2);
            break;
        }
        if (itemId != 0 && mailDb.GetInteger(2) != itemId) break;

        OriginalPacketBuilder packet(kMailResponseOpcode);
        packet.AddI32(playerId);
        packet.AddU8(7);
        packet.AddI32(mailId);
        packet.AddU8(mailType);
        packet.AddI32(itemId);
        const int boundedMessageLength = messageLength > 0 && messageLength <= 512 ? static_cast<int>(messageLength) : 0;
        packet.AddU16(boundedMessageLength);
        packet.AddBytes(message, static_cast<std::size_t>(boundedMessageLength));
        if (itemId != 0) AppendMailItemForOpen(mailDb, packet);
        const std::vector<u8>& bytes = packet.Bytes();
        CIOSocket::Write(bytes.data(), bytes.size());
        break;
    }
    case 6: {
        i32 mailId = 0;
        if (protocol::ReadPacket(payload, payloadSize, "d", &mailId) != nullptr) {
            db_.Reset();
            db_.Execute("DELETE Mail WHERE [MID] = %d AND [RPID] = %d", mailId, playerId);
        }
        break;
    }
    case mail_mode_from_main::reserveClaim: {
        i32 mailId = 0;
        i32 itemId = 0;
        const auto* end = protocol::ReadPacket(payload, payloadSize, "dd", &mailId, &itemId);
        if (end == nullptr || RemainingPacketBytes(payload, payloadSize, end) != 0) return;

        services::MailAttachmentItem item = {};
        const auto result = mailAttachments_.Reserve(playerId, mailId, itemId, item);
        if (result != services::MailAttachmentResult::Ready) {
            WriteOriginalPacket(kMailResponseOpcode, "dbdb", playerId, kMailErrorMode, mailId, static_cast<u8>(result));
            break;
        }

        OriginalPacketBuilder packet(kMailResponseOpcode);
        packet.AddI32(playerId);
        packet.AddU8(kMailAttachmentMode);
        packet.AddI32(mailId);
        packet.AddI32(itemId);
        if (itemId != 0) AppendMailItemForReceive(item, packet, itemId);
        const std::vector<u8>& bytes = packet.Bytes();
        CIOSocket::Write(bytes.data(), bytes.size());
        break;
    }
    case mail_mode_from_main::settleClaim: {
        i32 mailId = 0;
        u8 abort = 0;
        const auto* tail = protocol::ReadPacket(payload, payloadSize, "db", &mailId, &abort);
        if (tail == nullptr || abort > 1) {
            mailAttachments_.DiscardWrites(playerId);
            return;
        }

        const auto tailSize = RemainingPacketBytes(payload, payloadSize, tail);
        services::MailClaimSettlement settlement = {};
        if (tailSize == 0) {
            if (abort == 1) mailAttachments_.Finish(playerId, mailId, true, nullptr, 0, settlement);
            else mailAttachments_.DiscardWrites(playerId);
            break;
        }

        services::MailAttachmentSummary summary = {};
        const auto* end = protocol::ReadPacket(tail, tailSize, "bddwbd", &summary.category, &summary.senderId,
                                               &summary.itemId, &summary.index, &summary.prefix, &summary.number);
        if (end == nullptr || RemainingPacketBytes(tail, tailSize, end) != 0) {
            mailAttachments_.DiscardWrites(playerId);
            return;
        }

        // Main also sends an all-zero summary when the DB reply outlives the player (0x40D93C).
        const bool absentPlayerAbort = abort == 1 && summary.category == 0 && summary.senderId == 0 &&
            summary.itemId == 0 && summary.index == 0 && summary.prefix == 0 && summary.number == 0;
        std::unique_lock<std::mutex> itemLock(itemIdMutex, std::defer_lock);
        if (abort == 0 && summary.itemId == 0) itemLock.lock();
        const i32 lastItemId = itemLock.owns_lock() ? s_lastInsertedItemId_ : 0;
        const bool finished = mailAttachments_.Finish(playerId, mailId, abort == 1, absentPlayerAbort ? nullptr : &summary,
                                                      lastItemId, settlement);
        using Kind = services::MailClaimWriteKind;
        const auto& target = settlement.itemWrites.target;
        if (itemLock.owns_lock()) {
            if (finished && target.kind == Kind::CreateItem) {
                s_lastInsertedItemId_ = target.itemId;
            }
            itemLock.unlock();
        }
        if (finished) {
            if (target.kind != Kind::None) {
                const auto& source = settlement.itemWrites.source;
                if (target.kind == Kind::CreditStack) {
                    LogDb(4, kMailAttachmentClaimReason, playerId, 0, target.itemId, target.index, target.amount, 0, 0);
                    if (source.kind == Kind::EraseSource) {
                        LogDb(1, kMailAttachmentClaimReason, playerId, 0, source.itemId, source.index, source.amount,
                              source.versionedInfo, 0);
                    }
                } else if (target.kind == Kind::CreateItem) {
                    LogDb(2, kMailAttachmentClaimReason, playerId, 0, target.itemId, target.index, target.amount, 0, 0);
                } else {
                    LogDb(3, kMailAttachmentClaimReason, playerId, playerId, target.itemId, target.index, target.amount, 0, 0);
                }
            } else {
                const auto& item = settlement.item;
                LogDb(3, kMailAttachmentClaimReason, playerId, playerId, summary.itemId, item.index, item.number, 0, 0);
            }
            if (settlement.price > 0) {
                const auto& wallet = settlement.payment.wallet;
                const auto& proceeds = settlement.payment.proceeds;
                LogDb(wallet.detached ? 3 : 4, kMailAttachmentClaimReason, playerId, 0, wallet.itemId,
                      wallet.index, wallet.detached ? 0 : -settlement.price, 0, 0);
                LogDb(14, 48, playerId, summary.senderId, proceeds.itemId, services::claimProceedsCategory,
                      proceeds.index, settlement.price, 0);
            }
            LogDb(14, kMailAttachmentClaimReason, playerId, summary.senderId, summary.itemId, summary.category,
                  summary.index, summary.prefix, summary.number);
        }
        break;
    }
    default:
        break;
    }
}

void CSocket::Login(int requestId, int accountId)
{
    // The original opens a local CDB at 0x416914 for the roster query.
    database::CDB rosterDb;
    const int maxPlayers = config::CDBConfig::s_nEvent < 2 ? 5 : 3;
    std::vector<LoginPlayerRow> players;

    LogErr(
        "SELECT TOP %d [PID], [Name], [Class], [Level], [GID], [Strength], [Health], [Intelligence], [Wisdom], [Dexterity], [Face], [Hair] FROM Player WHERE UID = %d ORDER BY [Level]",
        maxPlayers,
        accountId);
    rosterDb.Reset();
    if (rosterDb.Execute(
            "SELECT TOP %d [PID], [Name], [Class], [Level], [GID], [Strength], [Health], [Intelligence], [Wisdom], [Dexterity], [Face], [Hair] FROM Player WHERE UID = %d ORDER BY [Level]",
            maxPlayers,
            accountId)) {
        while (rosterDb.Fetch()) {
            LoginPlayerRow row = {};
            row.playerId = rosterDb.GetInteger(1);
            row.name = rosterDb.GetString(2);
            row.playerClass = rosterDb.GetInteger(3);
            row.level = rosterDb.GetInteger(4);
            row.guildId = rosterDb.GetInteger(5);
            row.strength = rosterDb.GetInteger(6);
            row.health = rosterDb.GetInteger(7);
            row.intelligence = rosterDb.GetInteger(8);
            row.wisdom = rosterDb.GetInteger(9);
            row.dexterity = rosterDb.GetInteger(10);
            row.face = rosterDb.GetInteger(11);
            row.hair = rosterDb.GetInteger(12);
            players.push_back(row);
        }
    }

    OriginalPacketBuilder playerPacket(0);
    playerPacket.AddI32(requestId);
    playerPacket.AddU8(static_cast<int>(players.size()));
    const std::size_t playerPayloadLengthOffset = playerPacket.AddU16Placeholder();
    const std::size_t playerRowsOffset = sizeof(protocol::DBPACKET) + sizeof(i32) + sizeof(u8) + sizeof(u16);

    for (std::vector<LoginPlayerRow>::const_iterator it = players.begin(); it != players.end(); ++it) {
        playerPacket.AddI32(it->playerId);
        playerPacket.AddString(it->name);
        playerPacket.AddU8(it->playerClass);
        playerPacket.AddU8(it->level);
        playerPacket.AddI32(it->guildId);
        playerPacket.AddU8(it->strength);
        playerPacket.AddU8(it->health);
        playerPacket.AddU8(it->intelligence);
        playerPacket.AddU8(it->wisdom);
        playerPacket.AddU8(it->dexterity);
        playerPacket.AddU8(it->face);
        playerPacket.AddU8(it->hair);
        const std::size_t itemCountOffset = playerPacket.AddCount();

        int itemCount = 0;
        LogErr("SELECT TOP 13 [Index] FROM Item WHERE [PID] = %d AND ( [Info] & %d) = %d", it->playerId, 17, 1);
        rosterDb.Reset();
        if (rosterDb.Execute("SELECT TOP 13 [Index] FROM Item WHERE [PID] = %d AND ( [Info] & %d) = %d", it->playerId, 17, 1)) {
            while (rosterDb.Fetch()) {
                playerPacket.AddU16(rosterDb.GetInteger(1));
                ++itemCount;
            }
        }
        playerPacket.SetU8(itemCountOffset, static_cast<u8>(itemCount));
    }

    const std::vector<u8>& playerBytes = playerPacket.Bytes();
    playerPacket.SetU16(playerPayloadLengthOffset, static_cast<u16>(playerBytes.size() - playerRowsOffset));
    CIOSocket::Write(playerBytes.data(), playerBytes.size());

    std::vector<DeletedPlayerRow> deletedPlayers;
    LogErr(
        "SELECT TOP 5 PlayerDeleted.PID, Name, [Level], Class, DayLeft = 14-datediff(dd, DeletedTime, getdate()) FROM PlayerDeleted, Player WHERE PlayerDeleted.UID = %d AND PlayerDeleted.PID= Player.PID ORDER BY DayLeft DESC",
        accountId);
    rosterDb.Reset();
    if (rosterDb.Execute(
            "SELECT TOP 5 PlayerDeleted.PID, Name, [Level], Class, DayLeft = 14-datediff(dd, DeletedTime, getdate()) FROM PlayerDeleted, Player WHERE PlayerDeleted.UID = %d AND PlayerDeleted.PID= Player.PID ORDER BY DayLeft DESC",
            accountId)) {
        while (rosterDb.Fetch() && deletedPlayers.size() < 5) {
            DeletedPlayerRow row = {};
            row.playerId = rosterDb.GetInteger(1);
            row.name = rosterDb.GetString(2);
            row.level = rosterDb.GetInteger(3);
            row.playerClass = rosterDb.GetInteger(4);
            row.dayLeft = rosterDb.GetInteger(5);
            deletedPlayers.push_back(row);
        }
    }

    OriginalPacketBuilder deletedPacket(protocol::ToWire(protocol::D2SOpcode::LoginDeletedPlayerList));
    deletedPacket.AddI32(requestId);
    deletedPacket.AddU8(static_cast<int>(deletedPlayers.size()));
    const std::size_t deletedPayloadLengthOffset = deletedPacket.AddU16Placeholder();
    const std::size_t deletedRowsOffset = sizeof(protocol::DBPACKET) + sizeof(i32) + sizeof(u8) + sizeof(u16);

    for (std::vector<DeletedPlayerRow>::const_iterator it = deletedPlayers.begin(); it != deletedPlayers.end(); ++it) {
        deletedPacket.AddI32(it->playerId);
        deletedPacket.AddString(it->name);
        deletedPacket.AddU8(it->level);
        deletedPacket.AddU8(it->playerClass);
        deletedPacket.AddU8(it->dayLeft);
    }

    const std::vector<u8>& deletedBytes = deletedPacket.Bytes();
    deletedPacket.SetU16(deletedPayloadLengthOffset, static_cast<u16>(deletedBytes.size() - deletedRowsOffset));
    CIOSocket::Write(deletedBytes.data(), deletedBytes.size());
}

void CSocket::NewPlayer(const void* payload, std::size_t payloadSize)
{
    i32 requestId = 0;
    const char* name = nullptr;
    i32 accountId = 0;
    u8 playerClass = 0;
    u8 strengthAdd = 0;
    u8 healthAdd = 0;
    u8 intelligenceAdd = 0;
    u8 wisdomAdd = 0;
    u8 dexterityAdd = 0;
    u8 face = 0;
    u8 hair = 0;

    if (protocol::ReadPacket(
            payload,
            payloadSize,
            "dsdbbbbbbbb",
            &requestId,
            &name,
            &accountId,
            &playerClass,
            &strengthAdd,
            &healthAdd,
            &intelligenceAdd,
            &wisdomAdd,
            &dexterityAdd,
            &face,
            &hair)
        == nullptr) {
        LogErr("CSocket::NewPlayer() packet read failed");
        return;
    }

    if (playerClass > 2) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 2);
        return;
    }

    const int maxPlayers = 2 * (config::CDBConfig::s_nEvent == 0) + 3;
    int count = 0;
    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Player WHERE [UID] = %d", accountId) && db_.Fetch()) {
        count = db_.GetInteger(1);
    }
    if (count >= maxPlayers) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 3);
        return;
    }

    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM ReservedName WHERE [Name] = '%s'", name) && db_.Fetch() && db_.GetInteger(1) > 0) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 6);
        return;
    }

    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Player WHERE [Name] = '%s'", name) && db_.Fetch() && db_.GetInteger(1) > 0) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 4);
        return;
    }

    const int addedStats = strengthAdd + healthAdd + intelligenceAdd + wisdomAdd + dexterityAdd;
    if (addedStats != 5) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 5);
        return;
    }

    static const u8 kBaseStats[3][5] = {
        { 18, 16, 8, 8, 10 },
        { 8, 10, 18, 16, 8 },
        { 14, 10, 8, 10, 18 }
    };
    static const int kHpDenominator[3] = { 10, 14, 13 };
    static const int kMpDenominator[3] = { 13, 10, 12 };
    static const CreateRect kCreateRects[4] = {
        { 257064, 257961, 257381, 258397 },
        { 256806, 259175, 257135, 259598 },
        { 257135, 259191, 257590, 259562 },
        { 257590, 259203, 257907, 259573 }
    };
    static int s_createIndex = 0;

    const int finalStrength = strengthAdd + kBaseStats[playerClass][0];
    const int finalHealth = healthAdd + kBaseStats[playerClass][1];
    const int finalIntelligence = intelligenceAdd + kBaseStats[playerClass][2];
    const int finalWisdom = wisdomAdd + kBaseStats[playerClass][3];
    const int finalDexterity = dexterityAdd + kBaseStats[playerClass][4];
    const CreateRect& rect = kCreateRects[s_createIndex & 3];
    ++s_createIndex;
    const int x = RandomBetweenInclusive(rect.left, rect.right);
    const int y = RandomBetweenInclusive(rect.top, rect.bottom);
    const int curHp = 2 * finalHealth * finalHealth / kHpDenominator[playerClass] + 132;
    const int curMp = 2 * finalWisdom * finalWisdom / kMpDenominator[playerClass] + finalWisdom + 148;

    db_.Reset();
    const int insertResult = db_.ExecuteInsertUnique(
            "INSERT INTO Player ( [UID], [Name], [Class], [Strength], Health, Intelligence, Wisdom, Dexterity, [CurHP], [CurMP], [Map], [X], [Y], [Z], [Face], [Hair]) VALUES ( %d, '%s', %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
            accountId,
            name,
            playerClass,
            finalStrength,
            finalHealth,
            finalIntelligence,
            finalWisdom,
            finalDexterity,
            curHp,
            curMp,
            0,
            x,
            y,
            0,
            face,
            hair);
    if (insertResult != 0) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 0);
        return;
    }

    int playerId = 0;
    db_.Reset();
    if (db_.Execute("SELECT [PID] FROM Player WHERE [Name] = '%s'", name) && db_.Fetch()) {
        playerId = db_.GetInteger(1);
    }
    if (!playerId) {
        WriteOriginalPacket(kNewPlayerResponseOpcode, "db", requestId, 0);
        return;
    }

    LogDb(0, 2, playerId, accountId, 0, 0, 0, 0, 0);
    db_.Reset();
    db_.Execute("INSERT INTO Skill VALUES ( %d, 0, 1)", playerId);
    db_.Reset();
    db_.Execute("INSERT INTO Skill VALUES ( %d, 1, 1)", playerId);
    db_.Reset();
    db_.Execute("INSERT INTO Skill VALUES ( %d, 11, 1)", playerId);
    if (!config::CDBConfig::s_nEvent) {
        db_.Reset();
        db_.Execute("INSERT INTO Skill VALUES ( %d, 62, 1)", playerId);
    }
    if (playerClass == 1) {
        db_.Reset();
        db_.Execute("INSERT INTO Skill VALUES ( %d, 4, 1)", playerId);
    }
    db_.Reset();
    questService_.InsertQuestFlag(playerId, 9001, 1, 0);
    WriteOriginalPacket(kNewPlayerResponseOpcode, "dbdb", requestId, 1, playerId, playerClass);
}

void CSocket::InitCodepage(int codepage)
{
    codepage_ = codepage;
}

void CSocket::SaveRevivalPt(int playerId, int revivalId)
{
    playerService_.SaveRevivalPoint(playerId, revivalId);
}

void CSocket::EventSave(int playerId, int count, const void* payload, std::size_t payloadSize)
{
    // F5 4174F0: the CDB owns its statement for this entire EventSave.
    database::CDB eventDb;
    const u8* cursor = static_cast<const u8*>(payload);
    std::size_t remaining = payloadSize;
    for (int index = 0; index < count; ++index) {
        u8 eventType = 0;
        i32 value = 0;
        const u8* next = protocol::ReadPacket(cursor, remaining, "bd", &eventType, &value);
        if (next == nullptr) return;

        // 417567 binds the loop-count argument itself; 41B1CA zeros it
        // before SELECT COUNT(*). The fetched count is the next loop limit.
        count = 0;
        SQLLEN countLength = 0;
        eventDb.BindCol(SQL_C_LONG, &count, sizeof(count), &countLength);
        if (eventDb.Execute("SELECT COUNT(*) FROM Event WHERE PID=%d AND Type=%d", playerId, eventType)
            && eventDb.Fetch() && count > 0) {
            eventDb.Reset();
            eventDb.Execute("UPDATE Event SET nF1=%d WHERE PID=%d AND Type=%d", value, playerId, eventType);
        } else {
            // SELECT/Fetch failure still attempts INSERT, as at 4175CB.
            eventDb.Reset();
            eventDb.Execute("INSERT INTO Event VALUES (%d,%d,%d)", playerId, eventType, value);
        }

        remaining -= static_cast<std::size_t>(next - cursor);
        cursor = next;
    }
}
void CSocket::CheckEventPlayerName(int requestId, int eventCode, const void* payload, std::size_t payloadSize)
{
    if (eventCode != 3) return;

    const char* name = nullptr;
    if (protocol::ReadPacket(payload, payloadSize, "s", &name) == nullptr) return;

    int result = 9;
    int accountId = 0;
    // F5 417667..4176E1 owns a local statement. Bind the input as data so a
    // quote or SQL-shaped name cannot change the sponsor lookup predicate.
    database::CDB db;
    const auto length = std::strlen(name);
    SQLLEN indicator = SQL_NTS;
    db.BindParam(1, SQL_PARAM_INPUT, SQL_C_CHAR, SQL_VARCHAR,
        length ? static_cast<SQLULEN>(length) : 1, 0,
        const_cast<char*>(name), static_cast<SQLLEN>(length + 1), &indicator);
    if (db.Execute("SELECT [UID] FROM Player WHERE [Name] = ?") && db.Fetch()) {
        accountId = db.GetInteger(1);
    } else {
        result = 6;
    }

    WriteOriginalPacket(kEventResponseOpcode, "dbbbd", requestId, 3, 0, result, accountId);
}

void CSocket::GuildCreateSecedeCheck(int playerId, int count, const void* payload, std::size_t payloadSize)
{
    const u8* cursor = static_cast<const u8*>(payload);
    std::size_t remaining = payloadSize;
    for (int index = 0; index < count; ++index) {
        i32 memberPlayerId = 0;
        const u8* next = protocol::ReadPacket(cursor, remaining, "d", &memberPlayerId);
        if (next == nullptr) return;

        int secedeDate = 0;
        if (guildService_.GetSecedeDate(memberPlayerId, &secedeDate)) {
            if ((config::CDBConfig::s_nSystemFlags & 0x100) == 0 && secedeDate > static_cast<int>(std::time(nullptr))) {
                WriteOriginalPacket(kGuildCreateSecedeCheckResponseOpcode, "ddd", playerId, memberPlayerId, secedeDate);
                return;
            }
            guildService_.DeleteSecedeRecord(memberPlayerId);
        }

        remaining -= static_cast<std::size_t>(next - cursor);
        cursor = next;
    }

    WriteOriginalPacket(kGuildCreateSecedeCheckResponseOpcode, "ddd", playerId, 0, 0);
}

void CSocket::GuildSecedeCheck(int playerId, int targetPlayerId, int guildId)
{
    // F5 417871..417939 retains one local statement through the reply.
    database::CDB operationDb;
    services::GuildService operationGuild(operationDb);
    int secedeDate = 0;
    if (operationGuild.GetSecedeDate(targetPlayerId, &secedeDate)) {
        if ((config::CDBConfig::s_nSystemFlags & 0x100) == 0 && secedeDate > static_cast<int>(std::time(nullptr))) {
            WriteOriginalPacket(kGuildSecedeCheckResponseOpcode, "ddd", playerId, guildId, secedeDate);
            return;
        }
        operationGuild.DeleteSecedeRecord(targetPlayerId);
    }

    WriteOriginalPacket(kGuildSecedeCheckResponseOpcode, "ddd", playerId, guildId, 0);
}

void CSocket::GuildSameNameCheck(int playerId, const char* guildName)
{
    int count = 0;
    guildService_.GuildSameNameCount(guildName, &count);
    WriteOriginalPacket(kGuildSameNameCheckResponseOpcode, "dbs", playerId, static_cast<u8>(count), guildName);
}

void CSocket::GuildCreate(int guildId, const char* guildName)
{
    guildService_.GuildCreate(guildId, guildName);
}

void CSocket::GuildConflux(int guildId, int playerId)
{
    guildService_.GuildConflux(guildId, playerId);
}

void CSocket::GuildSecederDelete(int playerId)
{
    guildService_.DeleteSecedeRecord(playerId);
}

void CSocket::GuildAppointment(int playerId, int guildClass, int date)
{
    guildService_.GuildAppointment(playerId, guildClass, date);
}

void CSocket::GuildTitleChange(int guildId, int guildClass, const char* title)
{
    guildService_.GuildTitleChange(guildId, guildClass, title);
}

void CSocket::GuildTodayMessageChange(int guildId, const char* message)
{
    guildService_.GuildTodayMessageChange(guildId, message);
}

void CSocket::GuildAddExp(int guildId, int playerId, int exp)
{
    // F5 417EE1..417F30 keeps an operation-local statement through the audit.
    database::CDB db;
    services::GuildService::GuildAddExp(db, guildId, exp);
    LogDb(0, 32, playerId, guildId, 0, exp, 0, 0, 0);
}

void CSocket::GuildSetRankPermissions(int guildId, int subLeaderAble, int centurionAble, int tenAble, int regularAble, int tempAble)
{
    guildService_.GuildSetRankPermissions(guildId, subLeaderAble, centurionAble, tenAble, regularAble, tempAble);
}

void CSocket::CheckNewPlayer(int requestId, int resultContext, int accountId, const char* classText, const char* name)
{
    int count = 0;
    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Player WHERE [UID] = %d", accountId) && db_.Fetch()) {
        count = db_.GetInteger(1);
    }
    if (count > 2) {
        WriteOriginalPacket(kEndResponseOpcode, "dbbss", requestId, 3, resultContext, "", "");
        return;
    }

    count = 0;
    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Player WHERE [Name] = '%s'", name) && db_.Fetch()) {
        count = db_.GetInteger(1);
    }
    if (count > 0) {
        WriteOriginalPacket(kEndResponseOpcode, "dbbss", requestId, 4, resultContext, "", "");
        return;
    }

    WriteOriginalPacket(kEndResponseOpcode, "dbbss", requestId, 2, resultContext, classText, name);
}

void CSocket::LoadPlayerByName(int requestId, int resultContext, int accountId, const char* name, const char* displayName)
{
    int result = 6;
    OriginalPacketBuilder packet(kLoadPlayerByNameResponseOpcode);
    packet.AddI32(requestId);
    packet.AddI32(resultContext);
    const std::size_t resultOffset = packet.Size();
    packet.AddU8(result);

    int playerId = 0;
    db_.Reset();
    if (db_.Execute("SELECT * FROM Player WHERE [Name] = '%s'", name) && db_.Fetch() && accountId == db_.GetInteger(1)) {
        playerId = db_.GetInteger(2);
        const int admin = db_.GetInteger(3);
        if (admin == 1) {
            result = 7;
        } else {
            const std::size_t playerLengthOffset = packet.Size();
            packet.AddU8(0);
            const std::size_t playerStart = packet.Size();
            packet.AddString(displayName != nullptr ? displayName : "");
            packet.AddU8(admin);
            packet.AddU8(db_.GetInteger(5));
            packet.AddU8(db_.GetInteger(6));
            packet.AddU8(db_.GetInteger(7));
            packet.AddU16(db_.GetInteger(8));
            packet.AddI64(db_.GetInt64(9));
            packet.AddU8(db_.GetInteger(12));
            packet.AddU8(db_.GetInteger(13));
            packet.AddU8(db_.GetInteger(14));
            packet.AddU8(db_.GetInteger(15));
            packet.AddU8(db_.GetInteger(16));
            packet.AddU16(db_.GetInteger(17));
            packet.AddU16(db_.GetInteger(18));
            packet.AddU16(db_.GetInteger(19));
            packet.AddU16(db_.GetInteger(20));
            packet.AddU8(db_.GetInteger(21));
            packet.AddU8(db_.GetInteger(22));
            packet.AddI32(db_.GetInteger(23));
            packet.AddI32(db_.GetInteger(24));
            packet.AddI32(db_.GetInteger(25));
            packet.AddU8(db_.GetInteger(26));
            packet.AddU8(db_.GetInteger(27));
            packet.AddU8(db_.GetInteger(28));
            packet.SetU8(playerLengthOffset, static_cast<u8>(packet.Size() - playerStart));

            const std::size_t itemCountOffset = packet.Size();
            packet.AddU8(0);
            db_.Reset();
            if (db_.Execute("SELECT TOP %d * FROM Item WHERE [PID] = %d AND ( [Info] & %d) = 0", 72, playerId, 16)) {
                while (db_.Fetch()) {
                    packet.AddI32(0);
                    packet.AddU16(db_.GetInteger(3));
                    packet.AddU8(db_.GetInteger(4));
                    packet.AddI32(db_.GetInteger(5));
                    packet.AddI32(db_.GetInteger(6));
                    for (SQLUSMALLINT column = 7; column <= 17; ++column) {
                        packet.AddU8(db_.GetInteger(column));
                    }
                    packet.IncrementCount(itemCountOffset);
                }
            }

            const std::size_t skillCountOffset = packet.Size();
            packet.AddU8(0);
            db_.Reset();
            if (db_.Execute("SELECT TOP 64 [Index], [Level] FROM Skill WHERE [PID] = %d", playerId)) {
                while (db_.Fetch()) {
                    packet.AddU8(db_.GetInteger(1));
                    packet.AddU8(db_.GetInteger(2));
                    packet.IncrementCount(skillCountOffset);
                }
            }

            const std::size_t questCountOffset = packet.Size();
            packet.AddU8(0);
            db_.Reset();
            if (db_.Execute("SELECT * FROM Quest WHERE [PID] = %d", playerId)) {
                while (db_.Fetch()) {
                    packet.AddU16(db_.GetInteger(2));
                    packet.AddU8(db_.GetInteger(3));
                    packet.AddU8(db_.GetInteger(4));
                    packet.IncrementCount(questCountOffset);
                }
            }
            result = 1;
        }
    }

    packet.SetU8(resultOffset, static_cast<u8>(result));
    const std::vector<u8>& bytes = packet.Bytes();
    CIOSocket::Write(bytes.data(), bytes.size());
}

void CSocket::CreatePlayer(int requestId, int accountId, const void* payload, std::size_t payloadSize)
{
    const char* name = nullptr;
    const u8* cursor = protocol::ReadPacket(payload, payloadSize, "s", &name);
    if (cursor == nullptr) return;
    std::size_t remaining = RemainingPacketBytes(payload, payloadSize, cursor);

    int count = 0;
    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Player WHERE [Name] = '%s'", name) && db_.Fetch()) {
        count = db_.GetInteger(1);
    }
    if (count > 0) {
        WriteOriginalPacket(kEndNewPlayerResponseOpcode, "db", requestId, 4);
        return;
    }

    u8 admin = 0, playerClass = 0, specialty = 0, level = 0, strength = 0, health = 0, intelligence = 0, wisdom = 0;
    u8 dexterity = 0, killed = 0, map = 0, face = 0, hair = 0, revivalId = 0;
    u16 contribute = 0, curHp = 0, curMp = 0, puPoint = 0, suPoint = 0;
    i64 exp = 0;
    i32 x = 0, y = 0, z = 0;
    cursor = protocol::ReadPacket(
        cursor,
        remaining,
        "bbbbwIbbbbbwwwwbbdddbbb",
        &admin,
        &playerClass,
        &specialty,
        &level,
        &contribute,
        &exp,
        &strength,
        &health,
        &intelligence,
        &wisdom,
        &dexterity,
        &curHp,
        &curMp,
        &puPoint,
        &suPoint,
        &killed,
        &map,
        &x,
        &y,
        &z,
        &face,
        &hair,
        &revivalId);
    if (cursor == nullptr) return;
    remaining = RemainingPacketBytes(payload, payloadSize, cursor);

    db_.Reset();
    if (db_.ExecuteInsertUnique(
            "INSERT INTO Player ( [UID], [Admin], [Name], [Class], [Specialty], [Level], [Contribute], [Exp], [Strength], [Health], [Intelligence], [Wisdom], [Dexterity], [CurHP], [CurMP], [PUPoint], [SUPoint], [Killed], [Map], [X], [Y], [Z], [Face], [Hair], [RevivalId]) VALUES ( %d, %d, '%s', %d, %d, %d, %d, %I64d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
            accountId,
            admin,
            name,
            playerClass,
            specialty,
            level,
            contribute,
            exp,
            strength,
            health,
            intelligence,
            wisdom,
            dexterity,
            curHp,
            curMp,
            puPoint,
            suPoint,
            killed,
            map,
            x,
            y,
            z,
            face,
            hair,
            revivalId)
        != 0) {
        WriteOriginalPacket(kEndNewPlayerResponseOpcode, "db", requestId, 0);
        return;
    }

    int playerId = 0;
    db_.Reset();
    if (!(db_.Execute("SELECT [PID] FROM Player WHERE [Name] = '%s'", name) && db_.Fetch())) {
        WriteOriginalPacket(kEndNewPlayerResponseOpcode, "db", requestId, 0);
        return;
    }
    playerId = db_.GetInteger(1);

    u8 rowCount = 0;
    cursor = protocol::ReadPacket(cursor, remaining, "b", &rowCount);
    if (cursor == nullptr) return;
    remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    for (int index = 0; index < rowCount; ++index) {
        i32 itemId = 0, info = 0, number = 0;
        u16 itemIndex = 0;
        u8 prefix = 0, maxEnd = 0, curEnd = 0, setGem = 0, xAttack = 0, xMagic = 0, xDefense = 0;
        u8 xHit = 0, xDodge = 0, protect = 0, special = 0, scale = 0;
        cursor = protocol::ReadPacket(
            cursor,
            remaining,
            "dwbddbbbbbbbbbbb",
            &itemId,
            &itemIndex,
            &prefix,
            &info,
            &number,
            &maxEnd,
            &curEnd,
            &setGem,
            &xAttack,
            &xMagic,
            &xDefense,
            &xHit,
            &xDodge,
            &protect,
            &special,
            &scale);
        if (cursor == nullptr) return;
        {
            std::lock_guard<std::mutex> guard(itemIdMutex);
            s_lastInsertedItemId_ = itemId;
        }
        db_.Reset();
        db_.Execute(
            "INSERT INTO Item VALUES ( %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d, %d)",
            playerId,
            itemId,
            itemIndex,
            prefix,
            info,
            number,
            maxEnd,
            curEnd,
            setGem,
            xAttack,
            xMagic,
            xDefense,
            xHit,
            xDodge,
            protect,
            special,
            scale);
        remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    }

    cursor = protocol::ReadPacket(cursor, remaining, "b", &rowCount);
    if (cursor == nullptr) return;
    remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    for (int index = 0; index < rowCount; ++index) {
        u8 skillIndex = 0;
        u8 skillLevel = 0;
        cursor = protocol::ReadPacket(cursor, remaining, "bb", &skillIndex, &skillLevel);
        if (cursor == nullptr) return;
        db_.Reset();
        db_.Execute("INSERT INTO Skill VALUES ( %d, %d, %d)", playerId, skillIndex, skillLevel);
        remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    }

    cursor = protocol::ReadPacket(cursor, remaining, "b", &rowCount);
    if (cursor == nullptr) return;
    remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    for (int index = 0; index < rowCount; ++index) {
        u16 quest = 0;
        u8 flag = 0;
        u8 clear = 0;
        cursor = protocol::ReadPacket(cursor, remaining, "wbb", &quest, &flag, &clear);
        if (cursor == nullptr) return;
        db_.Reset();
        questService_.InsertQuestFlag(playerId, quest, flag, clear);
        remaining = RemainingPacketBytes(payload, payloadSize, cursor);
    }

    WriteOriginalPacket(kEndNewPlayerResponseOpcode, "db", requestId, 1);
}

void CSocket::InsertPKBulletin(const char* guildName, const char* catchName, const char* assassinName)
{
    db_.Reset();
    db_.Execute("INSERT INTO PKBulletin VALUES ( '%s', '%s', '%s')", guildName, catchName, assassinName);
}

void CSocket::LoadPKBulletin()
{
    CIOBuffer* buffer = CIOBuffer::Alloc();
    u16* size = reinterpret_cast<u16*>(buffer->Data());
    buffer->Data()[2] = kLoadPKBulletinResponseOpcode;
    char* packet = buffer->Data() + sizeof(protocol::DBPACKET);
    u8* count = reinterpret_cast<u8*>(packet++);
    *count = 0;
    char guildName[20] = {};
    char catchName[20] = {};
    char assassinName[20] = {};
    SQLLEN stringIndicator = 0;

    database::CDB db;
    db.BindCol(SQL_C_CHAR, guildName, 17, &stringIndicator);
    db.BindCol(SQL_C_CHAR, catchName, 17, &stringIndicator);
    db.BindCol(SQL_C_CHAR, assassinName, 17, &stringIndicator);
    if (db.Execute("SELECT TOP %d [NameGuild], [NameCatch], [NameAssassin] FROM PKBulletin ORDER BY [Index] DESC", 20)) {
        while (db.Fetch()) {
            packet = PutOriginalString(packet, guildName);
            packet = PutOriginalString(packet, catchName);
            packet = PutOriginalString(packet, assassinName);
            ++*count;
        }
    }

    if (*count != 0) {
        *size = static_cast<u16>(packet - buffer->Data());
        buffer->Resize(*size);
        CIOSocket::Write(buffer);
    } else {
        buffer->Release();
    }
}

void CSocket::LoadGuildCastle()
{
    std::vector<GuildCastleRow> rows;
    db_.Reset();
    if (db_.Execute("SELECT * FROM GuildCastle")) {
        while (db_.Fetch()) {
            GuildCastleRow row = {};
            row.castleId = db_.GetInteger(1);
            row.guildId = db_.GetInteger(2);
            row.tax = db_.GetInteger(3);
            row.taxRate = db_.GetInteger(4);
            row.gateLimit = db_.GetInteger(5);
            rows.push_back(row);
        }
    }

    for (std::vector<GuildCastleRow>::const_iterator it = rows.begin(); it != rows.end(); ++it) {
        OriginalPacketBuilder packet(kLoadGuildCastleResponseOpcode);
        packet.AddU8(1);
        packet.AddI32(it->castleId);
        packet.AddI32(it->guildId);
        packet.AddI32(it->tax);
        packet.AddU8(it->taxRate);
        packet.AddU8(it->gateLimit);
        if (it->guildId) {
            AppendGuildInfo(db_, packet, it->guildId, 1);
        }

        const std::vector<u8>& bytes = packet.Bytes();
        CIOSocket::Write(bytes.data(), bytes.size());
    }

    WriteOriginalPacket(kLoadGuildCastleResponseOpcode, "b", 0);
}

void CSocket::WarInit()
{
    std::vector<GuildWarRow> rows;
    db_.Reset();
    if (db_.Execute("SELECT * FROM GuildWar")) {
        while (db_.Fetch()) {
            GuildWarRow row = {};
            row.guildId1 = db_.GetInteger(1);
            row.guildId2 = db_.GetInteger(2);
            row.leaderPlayerId = db_.GetInteger(3);
            rows.push_back(row);
        }
    }

    OriginalPacketBuilder packet(kWarInitResponseOpcode);
    std::size_t countOffset = packet.Size();
    packet.AddU8(0);
    int count = 0;

    for (std::vector<GuildWarRow>::const_iterator it = rows.begin(); it != rows.end(); ++it) {
        packet.AddI32(it->guildId1);
        packet.AddI32(it->guildId2);
        packet.AddI32(it->leaderPlayerId);

        db_.Reset();
        std::string guildName;
        if (db_.Execute("SELECT [Name] FROM Guild WHERE GID=%d", it->leaderPlayerId) && db_.Fetch()) {
            guildName = db_.GetString(1);
        } else {
            LogErr("CSocket::WarInit() guild not find (gid:%d)", it->leaderPlayerId);
            return;
        }
        packet.AddString(guildName);

        db_.Reset();
        std::string leaderName;
        if (db_.Execute("SELECT [Name] FROM Player WHERE PID=%d", it->leaderPlayerId) && db_.Fetch()) {
            leaderName = db_.GetString(1);
        } else {
            LogErr("CSocket::WarInit() Leader not find (gid:%d)", it->leaderPlayerId);
            return;
        }
        packet.AddString(leaderName);

        ++count;
        packet.SetU8(countOffset, static_cast<u8>(count));
        if (count >= 150) {
            const std::vector<u8>& bytes = packet.Bytes();
            CIOSocket::Write(bytes.data(), bytes.size());
            packet = OriginalPacketBuilder(kWarInitResponseOpcode);
            countOffset = packet.Size();
            packet.AddU8(0);
            count = 0;
        }
    }

    packet.SetU8(countOffset, static_cast<u8>(count));
    const std::vector<u8>& bytes = packet.Bytes();
    CIOSocket::Write(bytes.data(), bytes.size());
    if (count) {
        WriteOriginalPacket(kWarInitResponseOpcode, "b", 0);
    }
}

void CSocket::GuildSetExp(const char* guildName, int exp)
{
    int guildId = 0;
    db_.Reset();
    if (db_.Execute("SELECT GID FROM Guild WHERE Name='%s'", guildName) && db_.Fetch()) {
        guildId = db_.GetInteger(1);
    }
    if (guildId) {
        guildService_.GuildSetExp(guildId, exp);
        LogDb(0, 32, 0, guildId, 0, exp, 0, 0, 0);
    }
}

void CSocket::GuildAllianceSetDate(int allianceId, int date)
{
    guildService_.GuildAllianceSetDate(allianceId, date);
    LogDb(11, 36, allianceId, 0, 0, date, 0, 0, 0);
}

void CSocket::GuildWarInsert(int guildId1, int guildId2, int guildId3)
{
    guildService_.GuildWarInsert(guildId1, guildId2, guildId3);
    LogDb(12, 37, 0, 0, 0, guildId1, guildId2, guildId3, 0);
}

void CSocket::GuildWarClear()
{
    guildService_.GuildWarClear();
}

void CSocket::GuildCastleSetTaxRate(int castleId, int taxRate)
{
    guildService_.GuildCastleSetTaxRate(castleId, taxRate);
}

void CSocket::GuildCastleSetGuild(int castleId, int guildId)
{
    guildService_.GuildCastleSetGuild(castleId, guildId);
    LogDb(12, 38, 0, 0, 0, castleId, guildId, 0, 0);
}

void CSocket::GuildCastleSetGateLimit(int castleId, int gateLimit)
{
    guildService_.GuildCastleSetGateLimit(castleId, gateLimit);
}

void CSocket::ProcessMLM(int mode, int playerId, const void* payload, std::size_t payloadSize)
{
    // Original 0x41526F owns one CDB for each ProcessMLM invocation.
    database::CDB mentoringDb;
    switch (mode) {
    case 0: {
        i32 relationPlayerId = 0;
        i32 level = 0;
        u8 relation = 0;
        const char* name = nullptr;
        u8 playerClass = 0;
        u8 nation = 0;
        if (protocol::ReadPacket(payload, payloadSize, "ddbsbb", &relationPlayerId, &level, &relation, &name, &playerClass, &nation) != nullptr) {
            mentoringDb.Reset();
            mentoringDb.Execute("INSERT INTO MLM VALUES ( %d, %d, '%s', %d, %d, %d, %d)", playerId, relation, name, relationPlayerId, level, playerClass, nation);
        }
        break;
    }
    case 1: {
        i32 relationPlayerId = 0;
        if (protocol::ReadPacket(payload, payloadSize, "d", &relationPlayerId) != nullptr) {
            mentoringDb.Reset();
            mentoringDb.ExecuteNoData("DELETE FROM MLM WHERE [PID] = %d AND [Relation] = %d AND [RPID] = %d", playerId, 4, relationPlayerId);
        }
        break;
    }
    case 2:
        mentoringDb.Reset();
        mentoringDb.ExecuteNoData(
            "DELETE FROM MLM WHERE ( [PID] = %d AND [Relation] IN ( %d, %d, %d)) OR ( [Relation] = %d AND [RPID] = %d)",
            playerId,
            1,
            2,
            3,
            3,
            playerId);
        mentoringDb.Reset();
        mentoringDb.ExecuteNoData(
            "DELETE FROM MLM WHERE [PID] IN ( SELECT [RPID] FROM MLM WHERE [PID] = %d AND [Relation] = %d) AND [Relation] = %d",
            playerId,
            4,
            1);
        break;
    case 3: {
        i32 delta = 0;
        if (protocol::ReadPacket(payload, payloadSize, "d", &delta) != nullptr) {
            mentoringDb.Reset();
            if (!mentoringDb.ExecuteNoData("UPDATE MLM SET [RPID] = [RPID] + %d WHERE [PID] = %d AND [Relation] = %d", delta, playerId, 0)) {
                mentoringDb.Reset();
                mentoringDb.Execute("INSERT INTO MLM VALUES ( %d, %d, '', %d, 0, 0, 0)", playerId, 0, delta);
            }
        }
        break;
    }
    case 4: {
        const char* message = nullptr;
        if (protocol::ReadPacket(payload, payloadSize, "s", &message) != nullptr) {
            mentoringDb.Reset();
            if (!mentoringDb.ExecuteNoData("UPDATE MLMMsg SET [Msg] = '%s' WHERE [PID] = %d", message, playerId)) {
                mentoringDb.Reset();
                mentoringDb.Execute("INSERT INTO MLMMsg VALUES ( %d, '%s')", playerId, message);
            }
        }
        break;
    }
    case 5: {
        u8 value = 0;
        i32 requestId = 0;
        if (protocol::ReadPacket(payload, payloadSize, "bd", &value, &requestId) != nullptr) {
            mentoringDb.Reset();
            if (mentoringDb.Execute("SELECT [Msg] FROM MLMMsg WHERE [PID] = %d", playerId) && mentoringDb.Fetch()) {
                WriteOriginalPacket(kEventResponseOpcode, "dbbbs", requestId, 5, 8, value, mentoringDb.GetString(1).c_str());
            }
        }
        break;
    }
    default:
        break;
    }
}

void CSocket::ProcessShortcut(int mode, int playerId, const void* payload, std::size_t payloadSize)
{
    u8 keys[40] = {};
    database::CDB shortcutDb;
    if (mode) {
        if (protocol::ReadPacket(payload, payloadSize, "m", keys, 40) == nullptr) return;

        if (!shortcutDb.ExecuteNoDataBinaryParam(keys, 40, "UPDATE Shortcut SET [Keys] = ? WHERE [PID] = %d", playerId)) {
            shortcutDb.Reset();
            shortcutDb.ExecuteInsertUniqueBinaryParam(keys, 40, "INSERT INTO Shortcut VALUES ( %d, ?)", playerId);
        }
    } else {
        i32 requestId = 0;
        if (protocol::ReadPacket(payload, payloadSize, "d", &requestId) == nullptr) return;

        if (shortcutDb.Execute("SELECT [Keys] FROM Shortcut WHERE [PID] = %d", playerId) &&
            shortcutDb.Fetch() && shortcutDb.GetBinary(1, keys, 40)) {
            WriteOriginalPacket(kProcessShortcutResponseOpcode, "dbm", requestId, 1, keys, 40);
        } else {
            WriteOriginalPacket(kProcessShortcutResponseOpcode, "db", requestId, 0);
        }
    }
}

void CSocket::CheckGuildStandard(int requestId, int guildId, int standardHighBits)
{
    (void)guildId;
    OriginalPacketBuilder packet(kGuildStandardResponseOpcode);
    packet.AddI32(requestId);
    const std::size_t countOffset = packet.Size();
    packet.AddI32(0);
    int count = 0;

    db_.Reset();
    if (db_.Execute("SELECT [Standard] FROM Guild WHERE ( [Standard] & 0xff00) = %d", standardHighBits)) {
        while (db_.Fetch()) {
            packet.AddU8(db_.GetInteger(1));
            ++count;
        }
    }
    packet.SetI32(countOffset, count);
    const std::vector<u8>& bytes = packet.Bytes();
    CIOSocket::Write(bytes.data(), bytes.size());
}

void CSocket::UpdateGuildStandard(int requestId, int guildId, int standard)
{
    int result = 0;
    int count = 0;
    db_.Reset();
    if (db_.Execute("SELECT COUNT(*) FROM Guild WHERE [Standard] = %d", standard) && db_.Fetch()) {
        count = db_.GetInteger(1);
    }
    if (!count) {
        db_.Reset();
        db_.Execute("UPDATE Guild SET [Standard] = %d WHERE [GID] = %d", standard, guildId);
        result = 1;
    }
    WriteOriginalPacket(kGuildStandardResponseOpcode, "dbdd", requestId, result, guildId, standard);
}

void CSocket::LoadTeleport(int requestId, int playerId)
{
    OriginalPacketBuilder packet(kLoadTeleportResponseOpcode);
    packet.AddI32(requestId);
    const std::size_t countOffset = packet.AddCount();
    int count = 0;

    // The original constructs a local CDB at 0x41A5FE for this query.
    database::CDB teleportDb;
    if (teleportDb.Execute("SELECT * FROM Teleport WHERE [PID] = %d", playerId)) {
        while (teleportDb.Fetch()) {
            packet.AddString(teleportDb.GetString(2));
            packet.AddU8(teleportDb.GetInteger(3));
            packet.AddI32(teleportDb.GetInteger(4));
            packet.AddI32(teleportDb.GetInteger(5));
            packet.AddI32(teleportDb.GetInteger(6));
            ++count;
        }
    }
    packet.SetU8(countOffset, static_cast<u8>(count));
    const std::vector<u8>& bytes = packet.Bytes();
    CIOSocket::Write(bytes.data(), bytes.size());
}

void CSocket::ProcessTeleport(int playerId, int mode, const char* locName, const void* payload, std::size_t payloadSize)
{
    database::CDB teleportDb;
    if (mode != 0) {
        if (mode == 1) {
            teleportDb.ExecuteNoData("DELETE FROM Teleport WHERE [PID] = %d AND [LocName] = '%s'", playerId, locName);
        } else if (mode == 2) {
            const char* newLocName = nullptr;
            if (protocol::ReadPacket(payload, payloadSize, "s", &newLocName) == nullptr) return;

            teleportDb.ExecuteNoData(
                "UPDATE Teleport SET [LocName] = '%s' WHERE [PID] = %d AND [LocName] = '%s'",
                newLocName,
                playerId,
                locName);
        }
        return;
    }

    u8 map = 0;
    i32 x = 0;
    i32 y = 0;
    i32 z = 0;
    if (protocol::ReadPacket(payload, payloadSize, "bddd", &map, &x, &y, &z) == nullptr) return;

    const int inserted = teleportDb.ExecuteInsertUnique(
        "INSERT INTO Teleport VALUES ( %d, '%s', %d, %d, %d, %d)",
        playerId,
        locName,
        map,
        x,
        y,
        z);
    WriteOriginalPacket(kSetTeleportResponseOpcode, "dbbs", playerId, 0, inserted == 0, locName);
}

void CSocket::ChangePlayerName(int requestId, int playerId, const char* oldName, const char* newName)
{
    // The original owns a statement for this command, independent of the socket.
    database::CDB db;
    if (db.ExecuteInsertUnique("UPDATE Player SET [Name] = '%s' WHERE [PID] = %d", newName, playerId) != 0) {
        WriteOriginalPacket(kChangePlayerNameResponseOpcode, "dbs", requestId, 0, newName);
        return;
    }

    db.Reset();
    db.ExecuteNoData("UPDATE MLM SET [Name] = '%s' WHERE [RPID] = %d AND [Relation] <> 0", newName, playerId);
    db.Reset();
    db.ExecuteNoData("UPDATE PKBulletin SET [NameCatch] = '%s' WHERE [NameCatch] = '%s'", newName, oldName);
    db.Reset();
    db.ExecuteNoData("UPDATE PKBulletin SET [NameAssassin] = '%s' WHERE [NameAssassin] = '%s'", newName, oldName);
    db.Reset();
    db.ExecuteNoData("UPDATE Friend SET [FName] = '%s' WHERE [FPID] = %d", newName, playerId);
    db.Reset();
    db.ExecuteNoData("UPDATE Mail SET [SName] = '%s' WHERE [SPID] = %d", newName, playerId);
    db.Reset();
    db.ExecuteNoData("UPDATE Mail SET [RName] = '%s' WHERE [RPID] = %d", newName, playerId);
    db.Reset();
    db.Execute("INSERT INTO NameChanged VALUES (GETDATE(), 0, %d, '%s', '%s')", playerId, oldName, newName);
    WriteOriginalPacket(kChangePlayerNameResponseOpcode, "dbs", requestId, 1, newName);
}

void CSocket::ChangeGuildName(int requestId, int guildId, const char* oldName, const char* newName)
{
    // F5 41AA51..41AB09 owns this statement for the entire command.
    database::CDB db;
    if (db.ExecuteInsertUnique("UPDATE Guild SET [Name] = '%s' WHERE [GID] = %d", newName, guildId) != 0) {
        WriteOriginalPacket(kChangeGuildNameResponseOpcode, "dbs", requestId, 0, newName);
        return;
    }

    db.Reset();
    db.ExecuteNoData("UPDATE PKBulletin SET [NameGuild] = '%s' WHERE [NameGuild] = '%s'", newName, oldName);
    db.Reset();
    db.Execute("INSERT INTO NameChanged VALUES (GETDATE(), 1, %d, '%s', '%s')", guildId, oldName, newName);
    WriteOriginalPacket(kChangeGuildNameResponseOpcode, "dbs", requestId, 1, newName);
}

void CSocket::InsertStatistics(int knight, int mage, int archer, int totalUser, int fishTrap, int privateShop, int currency)
{
    // Original 0x41AB41/0x41AB84 owns this statement for this operation only.
    database::CDB db;
    db.Execute(
        "INSERT INTO [Statistics] ([Knight], [Mage], [Archer], [TotalUser],[FishTrap], [PrivateShop], [Currency]) VALUES (%d, %d, %d, %d, %d, %d, %d)",
        knight,
        mage,
        archer,
        totalUser,
        fishTrap,
        privateShop,
        currency);
}

void CSocket::UpdatePlayerFaceHair(int playerId, int face, int hair)
{
    // F5 41ABC1/41AC14 owns the CDB for this invocation, including logging.
    database::CDB db;
    db.ExecuteNoData("UPDATE Player SET [Face] = %d, [Hair] = %d WHERE [PID] = %d", face, hair, playerId);
    LogDb(0, 52, playerId, 0, 0, face, hair, 0, 0);
}

void CSocket::NoopCDBCommand(int value1, int value2, int value3)
{
    (void)value1;
    (void)value2;
    (void)value3;
}

void CSocket::LoadEventPID(int playerId, int requestId)
{
    int eventId = 0;
    // F5 41AC78..41ACFD keeps an invocation-local statement and result.
    database::CDB db;
    if (db.Execute("SELECT Event FROM Event_PID WHERE [PID] = %d", playerId) && db.Fetch()) {
        eventId = db.GetInteger(1);
    }
    WriteOriginalPacket(kLoadEventPIDResponseOpcode, "ddd", playerId, eventId, requestId);
}

void CSocket::UpdateEventPID(int playerId, int eventId)
{
    // F5 41AD41..41AD70 owns a distinct CDB for each update.
    database::CDB db;
    db.Execute("UPDATE Event_PID SET [EVENT] = %d WHERE [PID] = %d", eventId, playerId);
}

int CSocket::RestoreDeletedPlayer(int accountId, int playerId)
{
    int count = 0;
    db_.Reset();
    if (!db_.Execute("SELECT COUNT(*) FROM Player WHERE [UID] = %d", accountId) || !db_.Fetch()) {
        return 3;
    }
    count = db_.GetInteger(1);
    if (count >= 5) return 1;

    int deletedAccountId = 0;
    db_.Reset();
    if (!db_.Execute("SELECT UID FROM PlayerDeleted WHERE [PID] = %d", playerId) || !db_.Fetch()) {
        return 2;
    }
    deletedAccountId = db_.GetInteger(1);

    db_.Reset();
    db_.Execute("UPDATE Player SET [UID] = %d WHERE [PID] = %d", deletedAccountId, playerId);
    db_.Reset();
    db_.Execute("DELETE FROM PlayerDeleted WHERE PID = %d", playerId);
    return 0;
}

void CSocket::RestoreRestUserItem(int playerId)
{
    db_.Reset();
    db_.ExecuteNoData("EXEC RestoreRestUserItem %d", playerId);
}

void CSocket::GuildDissolution(int guildId, int secedeDate)
{
    guildService_.GuildDissolution(guildId, secedeDate);
}

void CSocket::GuildSeceder(int playerId, int secedeDate)
{
    guildService_.GuildSeceder(playerId, secedeDate);
}

void CSocket::WriteOriginalPacket(u8 opcode, const char* format, ...)
{
    std::vector<u8> bytes(sizeof(protocol::DBPACKET));
    bytes[2] = opcode;

    va_list args;
    va_start(args, format);
    for (const char* cursor = format; cursor != nullptr && *cursor != '\0'; ++cursor) {
        switch (*cursor) {
        case 'b': {
            const u8 value = static_cast<u8>(va_arg(args, int));
            bytes.push_back(value);
            break;
        }
        case 'd': {
            const i32 value = va_arg(args, i32);
            const u8* first = reinterpret_cast<const u8*>(&value);
            bytes.insert(bytes.end(), first, first + sizeof(value));
            break;
        }
        case 'w': {
            const u16 value = static_cast<u16>(va_arg(args, int));
            const u8* first = reinterpret_cast<const u8*>(&value);
            bytes.insert(bytes.end(), first, first + sizeof(value));
            break;
        }
        case 's': {
            const char* value = va_arg(args, const char*);
            if (value != nullptr) {
                while (*value != '\0') {
                    bytes.push_back(static_cast<u8>(*value++));
                }
            }
            bytes.push_back(0);
            break;
        }
        case 'm': {
            const void* data = va_arg(args, const void*);
            const int length = va_arg(args, int);
            if (data != nullptr && length > 0) {
                const u8* first = static_cast<const u8*>(data);
                bytes.insert(bytes.end(), first, first + length);
            }
            break;
        }
        default:
            LogErr("CSocket::WriteOriginalPacket unsupported format '%c'", *cursor);
            break;
        }
    }
    va_end(args);

    const u16 size = static_cast<u16>(bytes.size());
    std::memcpy(bytes.data(), &size, sizeof(size));
    CIOSocket::Write(bytes.data(), bytes.size());
}

void CSocket::SaveAllProperty(const void* payload, std::size_t payloadSize)
{
    services::AllPropertyUpdate update;
    u8 level = 0;
    u8 specialty = 0;
    u16 contribute = 0;
    u8 guildRole = 0;
    u8 strength = 0;
    u8 health = 0;
    u8 intelligence = 0;
    u8 wisdom = 0;
    u8 dexterity = 0;
    u16 curHp = 0;
    u16 curMp = 0;
    u16 puPoint = 0;
    u16 suPoint = 0;
    u8 killed = 0;
    u8 map = 0;
    u8 levelChanged = 0;

    if (protocol::ReadPacket(
            payload,
            payloadSize,
            "dbbwIbbbbbbwwwwbbddddb",
            &update.playerId,
            &level,
            &specialty,
            &contribute,
            &update.exp,
            &guildRole,
            &strength,
            &health,
            &intelligence,
            &wisdom,
            &dexterity,
            &curHp,
            &curMp,
            &puPoint,
            &suPoint,
            &killed,
            &map,
            &update.x,
            &update.y,
            &update.z,
            &update.rage,
            &levelChanged)
        == nullptr) {
        LogErr("CSocket::SaveAllProperty() packet read failed");
        return;
    }

    update.level = level;
    update.specialty = specialty;
    update.contribute = contribute;
    update.guildRole = guildRole;
    update.strength = strength;
    update.health = health;
    update.intelligence = intelligence;
    update.wisdom = wisdom;
    update.dexterity = dexterity;
    update.curHp = curHp;
    update.curMp = curMp;
    update.puPoint = puPoint;
    update.suPoint = suPoint;
    update.killed = killed;
    update.map = map;
    update.levelChanged = levelChanged;

    // The original opens a local CDB at 0x413D3A for the save.
    database::CDB saveDb;
    services::PlayerService saveService(saveDb);
    if (saveService.SaveAllProperty(update) && update.levelChanged) {
        LogDb(0, 18, update.playerId, 0, 0, 26, update.level, 0, 0);
        LogDb(0, 18, update.playerId, 0, 0, 23, update.puPoint, 0, 0);
        LogDb(0, 18, update.playerId, 0, 0, 24, update.suPoint, 0, 0);
    }
}

void CSocket::LogDb(int group, int action, int playerId, int targetId, int itemId, int value1, int value2, int value3, int value4)
{
    // Original LOG_DB (0x40DD10) borrows a separate local CDB and ignores
    // Execute's result. This audit is independent of the caller's item SQL.
    database::CDB auditDb;
    auditDb.Execute("INSERT INTO Log VALUES ( GETDATE(), %d, %d, %d, %d, %d, %d, %d, %d, %d)",
        group, action, playerId, targetId, itemId, value1, value2, value3, value4);

    // Retained rebuilt observability; the original LOG_DB has no text route.
    logger_.Write(system::LogLevel::Info, "LOG_DB(%d,%d,%d,%d,%d,%d,%d,%d,%d)",
        group, action, playerId, targetId, itemId, value1, value2, value3, value4);
}

void CSocket::LogErr(const char* format, ...)
{
    char buffer[2048] = {};
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    logger_.Write(system::LogLevel::Error, "%s", buffer);
}

void CSocket::LogPacket(int type, int size, const char* buffer)
{
    if (buffer == nullptr) return;

    LogErr("LogPacket nType(%d) nSize(%d)\n", type, size);
    if (type == -1) {
        if (size > 1024) size = 1024;
    } else if (size > 64) {
        size = 64;
    }

    const char* cursor = buffer;
    while (size > 0) {
        char line[104] = {};
        char* out = line;
        int count = 0;
        while (size > 0 && count < 32) {
            const unsigned byte = static_cast<unsigned>(static_cast<u8>(*cursor++));
            const int written = std::snprintf(out, static_cast<std::size_t>(line + sizeof(line) - out), "%02x", byte);
            out += written;
            --size;
            ++count;
            if ((count & 3) == 0) {
                out += std::snprintf(out, static_cast<std::size_t>(line + sizeof(line) - out), " ");
            }
        }
        LogErr("%p: %s\n", buffer, line);
        buffer = cursor;
    }
}

void CSocket::OnRead(CIOBuffer& buffer)
{
    std::size_t remaining = buffer.Size();
    std::size_t offset = 0;
    const char* data = buffer.Data();

    while (remaining >= sizeof(u16)) {
        const u16 packetSize = *reinterpret_cast<const u16*>(data + offset);
        if (packetSize == 0 || remaining < packetSize) break;

        if (packetSize >= sizeof(protocol::DBPACKET)) {
            const protocol::DBPACKET* packet = reinterpret_cast<const protocol::DBPACKET*>(data + offset);
            const auto storageFrame = protocol::ReadStorageStackFrame(*packet);
            if (protocol::StartsStorageStackTransfer(storageFrame)) {
                const auto trailing = remaining - packetSize;
                const auto* next = data + offset + packetSize;
                // Retain the complete first frame while waiting for its possible companion.
                if (trailing < sizeof(u16)) break;
                const u16 nextSize = *reinterpret_cast<const u16*>(next);
                if (trailing < nextSize) break;

                if (nextSize >= sizeof(protocol::DBPACKET)) {
                    const auto* companion = reinterpret_cast<const protocol::DBPACKET*>(next);
                    protocol::StorageStackTransfer transfer;
                    if (protocol::ReadStorageStackTransfer(storageFrame, *companion, transfer)) {
                        BeginPacketProcessing();
                        CSyncPacket::QueueStorageTransfer(this, &buffer, packet, companion);
                        offset += nextSize;
                        remaining -= nextSize;
                    }
                }
                offset += packetSize;
                remaining -= packetSize;
                continue;
            }
            BeginPacketProcessing();
            if (packet->opcode < 0x1f) {
                CSyncPacket::Queue(this, &buffer, packet);
            } else if (packet->opcode < 0x51) {
                CSyncPacket::QueueCommand(this, &buffer, packet);
            } else {
                logger_.Write(system::LogLevel::Error, "Invalid packet Type at CSocket::OnRead\n");
                LogPacket(packet->opcode, packet->size, reinterpret_cast<const char*>(packet) + sizeof(protocol::DBPACKET));
            }
        }

        offset += packetSize;
        remaining -= packetSize;
    }

    Read(remaining);
}

} } // namespace dbsvrt::net
