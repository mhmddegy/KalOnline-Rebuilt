#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/protocol/AuthRewardPackets.h"
#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/protocol/LittleEndian.h"
#include "mainsvrt/protocol/MentoringPackets.h"
#include "mainsvrt/protocol/PacketOpcodes.h"
#include "mainsvrt/protocol/PlayerEvents.h"
#include "mainsvrt/system/Log.h"

#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

namespace mainsvrt {
namespace {

constexpr int maxAuthVersion = 2;
constexpr std::size_t versionPacketSize = 9;
constexpr std::size_t maxCredentialLength = 16;
constexpr std::size_t loginResultFieldsEnd = 21;
constexpr DWORD reconnectDelay = 10000;

bool CheckVersion(const std::vector<std::uint8_t>& frame, const CMainConfig& config, CLog& log)
{
    if (frame.size() < versionPacketSize) {
        return false;
    }
    const int version = frame[3];
    const int country = frame[8];
    if (version > maxAuthVersion) {
        log.Add(CLog::Error, "Auth version is different (AuthSvr:%d, MainSvr:%d)", version, maxAuthVersion);
        return false;
    }
    if (country != config.country) {
        log.Add(CLog::Error, "Country Code is different (AuthSvr:%d, MainSvr:%d)", country, config.country);
        return false;
    }
    return true;
}

} // namespace

CAuthPeer::CAuthPeer()
    : retryCancel_(CreateEventA(nullptr, TRUE, FALSE, nullptr))
{
}

CAuthPeer::~CAuthPeer()
{
    Close();
    if (retryCancel_) CloseHandle(retryCancel_);
}

bool CAuthPeer::Start(const CIOCompletionPort& port, const CMainConfig& config, CLog& log, HANDLE stop)
{
    port_ = &port;
    config_ = &config;
    log_ = &log;
    if (!Connect(stop)) {
        return false;
    }

    std::vector<std::uint8_t> frame;
    while (socket_.ReadFrame(frame, stop)) {
        if (frame[2] != protocol::auth_to_main::version) {
            OnPeerFrame(frame);
            continue;
        }
        if (Register(frame)) {
            return true;
        }
        break;
    }
    socket_.Close(true);
    return false;
}

bool CAuthPeer::Connect(HANDLE cancel)
{
    const auto connection = socket_.Connect(config_->authServer.c_str(), config_->authPort, cancel);
    if (connection == CStartupPeer::Result::ConnectFailed && !stopping_) {
        log_->Add(CLog::Error, "Can't connect to Auth Server");
    }
    return connection == CStartupPeer::Result::Connected && socket_.UseCompletionPort(*port_);
}

bool CAuthPeer::Register(const std::vector<std::uint8_t>& frame)
{
    if (!CheckVersion(frame, *config_, *log_)) {
        return false;
    }
    const auto serverId = static_cast<std::uint16_t>(config_->serverId);
    const std::uint8_t serverInfo[] = {
        6, 0, protocol::main_to_auth::serverInfo,
        static_cast<std::uint8_t>(serverId),
        static_cast<std::uint8_t>(serverId >> 8),
        static_cast<std::uint8_t>(config_->ageLimit)
    };
    registered_ = socket_.Write(serverInfo, sizeof serverInfo);
    log_->Add(CLog::Normal, "Auth server version (Version:%d)", static_cast<int>(frame[3]));
    if (registered_ && registrationCompleted_) {
        registrationCompleted_();
    }
    return true;
}

bool CAuthPeer::RequestLogin(std::uint32_t sessionId, const std::string& account, const std::string& password,
                             ClientEndpoint endpoint)
{
    if (!registered_ || account.size() > maxCredentialLength || password.size() > maxCredentialLength ||
        account.find('\0') != std::string::npos || password.find('\0') != std::string::npos) {
        return false;
    }

    std::array<std::uint8_t, 15 + 2 * maxCredentialLength> frame;
    const auto size = static_cast<std::uint16_t>(15 + account.size() + password.size());
    auto* out = protocol::WriteU16(frame.data(), size);
    *out++ = protocol::main_to_auth::login;
    out = protocol::WriteU32(out, sessionId);
    out = std::copy_n(account.c_str(), account.size() + 1, out);
    out = std::copy_n(password.c_str(), password.size() + 1, out);
    out = protocol::WriteU32(out, endpoint.address);
    protocol::WriteU16(out, endpoint.port);
    const bool written = socket_.Write(frame.data(), size);
    SecureZeroMemory(frame.data(), frame.size());
    return written;
}

void CAuthPeer::Logout(const AuthLogout& logout)
{
    if (!registered_) {
        return;
    }

    std::uint8_t frame[31];
    auto* out = protocol::WriteU16(frame, sizeof frame);
    *out++ = protocol::main_to_auth::logout;
    out = protocol::WriteU32(out, logout.sessionId);
    out = protocol::WriteU32(out, logout.accountId);
    out = protocol::WriteU32(out, logout.endpoint.address);
    out = protocol::WriteU16(out, logout.endpoint.port);
    *out++ = logout.authType;
    out = protocol::WriteU32(out, logout.customerId);
    out = protocol::WriteU32(out, logout.loginTime);
    out = protocol::WriteU32(out, logout.logoutTime);
    *out = logout.reason;
    socket_.Write(frame, sizeof frame);
}

void CAuthPeer::Relogin(const AuthRelogin& session)
{
    if (!registered_) {
        return;
    }

    std::uint8_t frame[26];
    auto* out = protocol::WriteU16(frame, sizeof frame);
    *out++ = protocol::main_to_auth::relogin;
    out = protocol::WriteU32(out, session.sessionId);
    out = protocol::WriteU32(out, session.accountId);
    out = protocol::WriteU32(out, session.endpoint.address);
    out = protocol::WriteU16(out, session.endpoint.port);
    *out++ = session.authType;
    out = protocol::WriteU32(out, 0);  // Ordinary sessions leave the stored customer ID at zero.
    protocol::WriteU32(out, session.expiration);
    socket_.Write(frame, sizeof frame);
}

void CAuthPeer::NotifyMentoringCharacterDeletion(std::uint32_t accountId)
{
    SendMentoringEvent(protocol::MentoringAuthAction::CharacterDeleted, 0, accountId, 0);
}

void CAuthPeer::SendMentoringEvent(protocol::MentoringAuthAction action, std::uint32_t requesterId,
                                   std::uint32_t requesterAccount, std::uint32_t otherActorId)
{
    if (!registered_) return;
    const auto frame = protocol::EncodeMentoringAuthRequest(action, requesterId, requesterAccount, otherActorId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CAuthPeer::RegisterEventSponsor(std::uint32_t actorId, std::uint32_t requesterAccountId, std::uint32_t sponsorAccountId)
{
    if (!registered_) return;
    const auto frame = protocol::EncodeSponsorRegistration(actorId, requesterAccountId, sponsorAccountId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CAuthPeer::AcknowledgeReward(std::uint32_t accountId, std::uint32_t flags, std::int32_t score, std::uint32_t itemIndex)
{
    if (!registered_) return;
    const auto frame = protocol::EncodeAuthRewardAcknowledgement(accountId, flags, score, itemIndex);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CAuthPeer::QueryReward(std::uint32_t accountId, std::uint32_t characterId)
{
    if (!registered_) return;
    const auto frame = protocol::EncodeAuthRewardQuery(accountId, characterId);
    socket_.Write(frame.data(), static_cast<int>(frame.size()));
}

void CAuthPeer::Monitor(CIOWaitLoop& waitLoop, std::function<void(AuthNotice)> noticeReceived,
                        std::function<void(const AuthLoginResult&)> loginReceived,
                        std::function<void()> loginUnavailable,
                        std::function<void()> registrationCompleted,
                        std::function<void(std::uint32_t)> kickReceived,
                        std::function<void(const protocol::SponsorEventReply&)> sponsorReceived,
                        std::function<void(const protocol::AuthRewardDelivery&)> rewardReceived)
{
    waitLoop_ = &waitLoop;
    noticeReceived_ = std::move(noticeReceived);
    loginReceived_ = std::move(loginReceived);
    loginUnavailable_ = std::move(loginUnavailable);
    registrationCompleted_ = std::move(registrationCompleted);
    kickReceived_ = std::move(kickReceived);
    sponsorReceived_ = std::move(sponsorReceived);
    rewardReceived_ = std::move(rewardReceived);
    socket_.Observe(*this);
}

bool CAuthPeer::OnPeerFrame(const std::vector<std::uint8_t>& frame)
{
    if (frame[2] == protocol::auth_to_main::version) {
        return Register(frame);
    }
    if (frame[2] == protocol::auth_to_main::login) {
        ReadLoginResult(frame);
    } else if (frame[2] == protocol::auth_to_main::kick) {
        if (frame.size() == 3 + sizeof(std::uint32_t) && kickReceived_) {
            kickReceived_(protocol::ReadU32(frame.data() + 3));
        }
    } else if (frame[2] == protocol::auth_to_main::event) {
        protocol::SponsorEventReply reply;
        if (sponsorReceived_ && protocol::DecodeSponsorEventReply(frame.data(), frame.size(), protocol::SponsorReplySource::Auth, reply)) {
            sponsorReceived_(reply);
        }
    } else if (frame[2] == protocol::auth_to_main::notice) {
        ReadNotice(frame);
    } else if (frame[2] == protocol::auth_to_main::rewardDelivery) {
        protocol::AuthRewardDelivery reward;
        if (rewardReceived_ && protocol::DecodeAuthRewardDelivery(frame.data(), frame.size(), reward)) rewardReceived_(reward);
    } else if (frame[2] > protocol::auth_to_main::lastAssigned) {
        log_->Add(CLog::Error, "invalid packet type at CAuthSocket::Process Type(%d)", static_cast<int>(frame[2]));
    }
    return true;
}

void CAuthPeer::ReadLoginResult(const std::vector<std::uint8_t>& frame)
{
    if (!registered_ || !loginReceived_ || frame.size() < loginResultFieldsEnd) {
        return;
    }
    // The original can append billing text. AuthSvrT also sends this reply with only the fixed fields.
    if (frame.size() > loginResultFieldsEnd &&
        std::find(frame.begin() + loginResultFieldsEnd, frame.end(), std::uint8_t{0}) == frame.end()) {
        return;
    }
    const auto* bytes = frame.data();
    loginReceived_({protocol::ReadU32(bytes + 3), protocol::ReadU32(bytes + 7), bytes[11], bytes[12],
                    protocol::ReadU32(bytes + 13), protocol::ReadU32(bytes + 17)});
}

void CAuthPeer::ReadNotice(const std::vector<std::uint8_t>& frame)
{
    constexpr std::size_t textOffset = 3 + sizeof(std::int32_t);
    if (frame.size() <= textOffset || !noticeReceived_) {
        return;
    }
    const auto textBegin = frame.begin() + textOffset;
    const auto terminator = std::find(textBegin, frame.end(), std::uint8_t{0});
    if (terminator == frame.end()) {
        return;
    }
    AuthNotice notice{};
    std::memcpy(&notice.minutes, frame.data() + 3, sizeof notice.minutes);
    notice.text.assign(textBegin, terminator);
    noticeReceived_(std::move(notice));
}

void CAuthPeer::OnPeerDisconnected()
{
    registered_ = false;
    if (!stopping_) {
        log_->Add(CLog::Error, "Connection closed from Auth Server");
        if (loginUnavailable_) {
            loginUnavailable_();
        }
        ScheduleRetry();
    }
}

void CAuthPeer::ScheduleRetry()
{
    if (retryCancel_ && !stopping_) {
        waitLoop_->Schedule(reconnectDelay, [this] {
            if (!stopping_) {
                port_->Post(*this, 0);
            }
        });
    }
}

void CAuthPeer::OnCompletion(bool success, DWORD, OVERLAPPED*) noexcept
{
    const std::lock_guard<std::mutex> lock(retryMutex_);
    if (!success || stopping_) {
        return;
    }
    if (Connect(retryCancel_)) {
        socket_.Observe(*this);
    } else {
        ScheduleRetry();
    }
}

void CAuthPeer::CancelRetry()
{
    stopping_ = true;
    registered_ = false;
    if (retryCancel_) SetEvent(retryCancel_);
    const std::lock_guard<std::mutex> lock(retryMutex_);
}

void CAuthPeer::Close()
{
    CancelRetry();
    socket_.Close();
}

void CAuthPeer::Stop(HANDLE cancel)
{
    CancelRetry();
    socket_.RequestClose(protocol::main_to_auth::close, cancel);
}

} // namespace mainsvrt
