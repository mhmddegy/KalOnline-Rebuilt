#pragma once

#include "mainsvrt/net/StartupPeer.h"
#include "mainsvrt/peers/ClientSessionMessages.h"

#include <functional>
#include <string>

namespace mainsvrt {

class CLog;
class CIOWaitLoop;
struct CMainConfig;
namespace protocol { struct SponsorEventReply; }
namespace protocol { struct AuthRewardDelivery; }
namespace protocol { enum class MentoringAuthAction : std::uint8_t; }

struct AuthNotice {
    std::int32_t minutes;
    std::string text;
};

class CAuthPeer final : private CPeerObserver, private CIOCompletionTarget {
public:
    CAuthPeer();
    ~CAuthPeer();

    bool Start(const CIOCompletionPort& port, const CMainConfig& config, CLog& log, HANDLE stop);
    void Monitor(CIOWaitLoop& waitLoop, std::function<void(AuthNotice)> noticeReceived,
                 std::function<void(const AuthLoginResult&)> loginReceived = {},
                 std::function<void()> loginUnavailable = {},
                 std::function<void()> registrationCompleted = {},
                 std::function<void(std::uint32_t)> kickReceived = {},
                 std::function<void(const protocol::SponsorEventReply&)> sponsorReceived = {},
                 std::function<void(const protocol::AuthRewardDelivery&)> rewardReceived = {});
    bool RequestLogin(std::uint32_t sessionId, const std::string& account, const std::string& password,
                      ClientEndpoint endpoint);
    void Logout(const AuthLogout& logout);
    void Relogin(const AuthRelogin& session);
    void NotifyMentoringCharacterDeletion(std::uint32_t accountId);
    void SendMentoringEvent(protocol::MentoringAuthAction action, std::uint32_t requesterId,
                            std::uint32_t requesterAccount, std::uint32_t otherActorId);
    void RegisterEventSponsor(std::uint32_t actorId, std::uint32_t requesterAccountId, std::uint32_t sponsorAccountId);
    void AcknowledgeReward(std::uint32_t accountId, std::uint32_t flags, std::int32_t score, std::uint32_t itemIndex);
    void QueryReward(std::uint32_t accountId, std::uint32_t characterId);
    unsigned PendingOutput() const { return socket_.PendingOutput(); }
    void Stop(HANDLE cancel);
    void Close();

private:
    bool Connect(HANDLE cancel);
    bool Register(const std::vector<std::uint8_t>& frame);
    void ReadLoginResult(const std::vector<std::uint8_t>& frame);
    void ReadNotice(const std::vector<std::uint8_t>& frame);
    void ScheduleRetry();
    void CancelRetry();
    bool OnPeerFrame(const std::vector<std::uint8_t>& frame) override;
    void OnPeerDisconnected() override;
    void OnCompletion(bool success, DWORD transferred, OVERLAPPED* overlapped) noexcept override;

    CStartupPeer socket_;
    const CIOCompletionPort* port_ = nullptr;
    const CMainConfig* config_ = nullptr;
    CLog* log_ = nullptr;
    CIOWaitLoop* waitLoop_ = nullptr;
    std::function<void(AuthNotice)> noticeReceived_;
    std::function<void(const AuthLoginResult&)> loginReceived_;
    std::function<void()> loginUnavailable_;
    std::function<void()> registrationCompleted_;
    std::function<void(std::uint32_t)> kickReceived_;
    std::function<void(const protocol::SponsorEventReply&)> sponsorReceived_;
    std::function<void(const protocol::AuthRewardDelivery&)> rewardReceived_;
    const HANDLE retryCancel_;
    std::atomic<bool> stopping_{false};
    std::atomic<bool> registered_{false};
    std::mutex retryMutex_;
};

} // namespace mainsvrt
