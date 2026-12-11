#include "ClientConnection.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/Mailbox.h"
#include "mainsvrt/system/Log.h"

#include <new>

namespace mainsvrt {

void CClientListener::RequestMailboxList(Connection& client)
{
    if (config_.systemFlags & protocol::system_flag::mailbox) {
        client.mailbox.clear();
        database_.RequestMailboxList(client.characterId);
    }
}

bool CClientListener::HandleMailboxRequest(Connection& client, std::uint8_t row,
                                           const std::uint8_t* data, std::size_t size)
{
    if (!(config_.systemFlags & protocol::system_flag::mailbox)) {
        return true;
    }
    const auto mode = CClientHandshake::DecodeByte(row, data[0]);
    using namespace protocol::client_to_main::mailbox_mode;
    if (mode == list) {
        RequestMailboxList(client);
        return true;
    }
    if (mode == send) {
        return SendMailboxDraft(client, row, data + 1, size - 1);
    }
    if (size < 1 + sizeof(std::uint32_t) ||
        (mode != readBody && mode != returnToSender && mode != deleteMail && mode != claim)) {
        return true;
    }
    const auto mailId = CClientHandshake::DecodeDword(row, data + 1);
    const auto entry = client.mailbox.find(mailId);
    if (entry == client.mailbox.end() || mailboxClaims_.count(mailId)) {
        return true;
    }
    if (mode == claim) {
        return HandleMailboxClaimRequest(client, entry->second);
    }
    if (mode == readBody) {
        database_.RequestMailboxBody(client.characterId, entry->second);
        return true;
    }
    if (mode == returnToSender) {
        if (entry->second.category != protocol::mailbox_category::attachment) {
            return true;
        }
        database_.RequestMailboxMutation(client.characterId, mailId, protocol::MailboxMutation::ReturnToSender);
        client.mailbox.erase(entry);
        return QueueMailboxNotice(client, protocol::main_to_client::mailbox_notice::returned, mailId);
    }
    // The original mode-9 branch accepts only these two cached categories.
    if (entry->second.awaitingClaimReadback ||
        (entry->second.category != protocol::mailbox_category::plain && entry->second.category != 4)) {
        return true;
    }
    client.mailbox.erase(entry);
    database_.RequestMailboxMutation(client.characterId, mailId, protocol::MailboxMutation::Delete);
    return QueueMailboxNotice(client, protocol::main_to_client::mailbox_notice::deleted, mailId);
}

bool CClientListener::QueueMailboxNotice(Connection& client, std::uint8_t status, std::uint32_t mailId)
{
    const auto frame = protocol::EncodeMailboxNotice(status, mailId);
    return QueueOutput(client, frame.data(), static_cast<DWORD>(frame.size()), true);
}

void CClientListener::OnDbMailboxReply(const DbMailboxReply& reply)
{
    const std::lock_guard<std::mutex> lock(mutex_);
    if (reply.mode == protocol::db_to_main::mailbox_mode::sendResult) {
        DeliverMailboxSendResult(reply);
        return;
    }
    if (reply.mode == protocol::db_to_main::mailbox_mode::reservedClaim) {
        DeliverMailboxClaimReply(reply);
        return;
    }
    if (reply.mode == protocol::db_to_main::mailbox_mode::readFailure && reply.size == 5) {
        const auto pending = mailboxClaims_.find(protocol::ReadU32(reply.payload));
        if (pending != mailboxClaims_.end() && pending->second.characterId == reply.characterId) {
            const auto owner = FindWorldCharacter(pending->second.worldId);
            mailboxClaims_.erase(pending);
            if (!owner || owner->characterId != reply.characterId) {
                return;
            }
        }
    }
    const auto session = loadedCharacterSessions_.find(reply.characterId);
    if (session == loadedCharacterSessions_.end()) {
        return;
    }
    const auto found = clients_.find(session->second);
    if (found == clients_.end() || found->second->socket == INVALID_SOCKET) {
        return;
    }
    const auto owner = found->second;
    auto& client = *owner;
    if (reply.mode == protocol::db_to_main::mailbox_mode::list) {
        DeliverMailboxList(client, reply);
    } else if (reply.mode == protocol::db_to_main::mailbox_mode::body ||
               reply.mode == protocol::db_to_main::mailbox_mode::readFailure) {
        DeliverMailboxReadReply(client, reply);
    }
}

void CClientListener::DeliverMailboxList(Connection& client, const DbMailboxReply& reply)
{
    const auto count = reply.payload[0];
    if (!count) {
        return;
    }
    if (count > protocol::maxMailboxListCount) {
        log_.Add(CLog::Error, "byCount > MAIL_MAX_LOAD at FRD_M_LOAD  PID(%d) Char(%s) UID(%d) Count(%d) ",
                 static_cast<int>(reply.characterId), client.loadedCharacter->name.c_str(),
                 static_cast<int>(client.accountId), static_cast<int>(count));
    }

    std::array<std::uint8_t, Connection::bufferSize> packet;
    const auto list = protocol::EncodeMailboxList(reply.payload + 1, reply.size - 1, count, reply.lastItemId,
                                                 packet.data(), packet.size());
    if (list.error == protocol::MailboxListError::AttachmentId) {
        log_.Add(CLog::Error, "CPlayer::MAILProcess()  :MAIL_M_LOAD  PID(%d) Char(%s) UID(%d) Count(%d) MID (%d) ",
                 static_cast<int>(reply.characterId), client.loadedCharacter->name.c_str(),
                 static_cast<int>(client.accountId), static_cast<int>(count), static_cast<int>(list.mailId));
        const auto hint = CClientHandshake::MakeCloseReply(client.sendRow, CClientHandshake::CloseReason::InvalidMailAttachment);
        const bool queued = QueueOutput(client, hint.data(), static_cast<DWORD>(hint.size()));
        LogoutClient(client, protocol::logout_reason::invalidMailAttachment);
        client.phase = Connection::Phase::SessionClosed;
        if (!queued) {
            Retire(client);
        }
        return;
    }
    if (!list.size) {
        return;
    }
    try {
        auto cache = client.mailbox;
        cache.reserve(cache.size() + list.entries.size());
        for (const auto& entry : list.entries) {
            cache.emplace(entry.mailId, entry);
        }
        client.mailbox.swap(cache);
    } catch (const std::bad_alloc&) {
        return;
    }
    if (!QueueOutput(client, packet.data(), list.size, true)) {
        Retire(client);
    }
}

void CClientListener::DeliverMailboxReadReply(Connection& client, const DbMailboxReply& reply)
{
    if (reply.mode == protocol::db_to_main::mailbox_mode::readFailure) {
        if (reply.size != 5) {
            return;
        }
        const auto mailId = protocol::ReadU32(reply.payload);
        const bool denied = reply.payload[4] == protocol::db_to_main::mailbox_read_status::denied;
        if (!denied) {
            client.mailbox.erase(mailId);
        }
        using namespace protocol::main_to_client::mailbox_notice;
        const auto status = denied ? readDenied : readNotFound;
        if (!QueueMailboxNotice(client, status, mailId)) {
            Retire(client);
        }
        return;
    }

    protocol::MailboxBody body{};
    if (!protocol::DecodeMailboxBody(reply.payload, reply.size, body)) {
        return;
    }
    const auto entry = client.mailbox.find(body.mail.mailId);
    if (entry == client.mailbox.end() || entry->second.attachmentId != body.mail.attachmentId ||
        entry->second.category != body.mail.category) {
        return;
    }
    std::array<std::uint8_t, Connection::bufferSize> packet;
    const auto size = protocol::EncodeMailboxBody(body, packet.data(), packet.size());
    if (size && !QueueOutput(client, packet.data(), size, true)) {
        Retire(client);
    }
}

} // namespace mainsvrt
