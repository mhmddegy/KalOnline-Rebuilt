#include <winsock2.h>
#include <process.h>

#include "mainsvrt/config/MainConfig.h"
#include "mainsvrt/config/ObjectConfig.h"
#include "mainsvrt/gui/StatusScreen.h"
#include "mainsvrt/net/ClientListener.h"
#include "mainsvrt/net/ClientVersion.h"
#include "mainsvrt/net/CompletionPort.h"
#include "mainsvrt/net/WaitLoop.h"
#include "mainsvrt/peers/AuthPeer.h"
#include "mainsvrt/peers/DatabasePeer.h"
#include "mainsvrt/protocol/ClientMessages.h"
#include "mainsvrt/system/Log.h"
#include "mainsvrt/world/ItemDefinitions.h"
#include "mainsvrt/world/ItemGroups.h"
#include "mainsvrt/world/MonsterDefinitions.h"
#include "mainsvrt/world/ServiceActors.h"
#include "mainsvrt/world/SkillDefinitions.h"
#include "mainsvrt/world/QuestDefinitions.h"
#include "mainsvrt/world/WorldMaps.h"
#include "../gui/OperatorDialogsResource.h"

#include <algorithm>
#include <atomic>
#include <ctime>
#include <deque>
#include <limits>
#include <mutex>
#include <string>
#include <utility>

namespace mainsvrt {
namespace {

constexpr char windowClass[] = "MAINSVR";
constexpr char windowTitle[] = "MainSvr";
constexpr UINT exitCommand = 105;
constexpr UINT stackDumpCommand = 32779;
constexpr UINT flushLogCommand = 32780;
constexpr UINT addWorkerCommand = 32781;
constexpr UINT stopServerCommand = 32777;
constexpr UINT showLogCommand = 32786;
constexpr UINT showStatusCommand = 32787;
constexpr UINT operatorNoticeCommand = 32791;
constexpr UINT protocolVersionCommand = 32795;
constexpr UINT_PTR statusTimer = 1;
constexpr UINT_PTR shutdownCountdownTimer = 2;
constexpr UINT_PTR shutdownGraceTimer = 3;
constexpr UINT statusInterval = 3000;
constexpr UINT countdownInterval = 10000;
constexpr UINT shutdownGraceInterval = 2000;
constexpr UINT shutdownFinished = WM_APP + 1;
constexpr UINT authNoticesReady = WM_APP + 2;

class Application {
public:
    ~Application();
    int Run(HINSTANCE instance, int show);

private:
    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam);
    static INT_PTR CALLBACK OperatorNoticeProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam);
    static INT_PTR CALLBACK ProtocolVersionProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam);
    static unsigned __stdcall StartThread(void* parameter);
    static unsigned __stdcall StopThread(void* parameter);
    unsigned Start();
    void Stop();
    void BeginStop(bool close);
    void ShowLog();
    void DumpWorkerStacks();
    void ShowStatus();
    void RefreshStatus();
    void QueueAuthNotice(AuthNotice notice);
    void ApplyAuthNotices();
    void ApplyAuthNotice(const AuthNotice& notice);
    bool CountdownAlreadyScheduled();
    void ScheduleShutdown(int minutes);
    void CancelShutdownCountdown();
    void AdvanceShutdownCountdown();

    CLog log_;
    CMainConfig config_;
    CObjectConfig objects_;
    CIOCompletionPort completionPort_;
    CIOWaitLoop waitLoop_;
    CDatabasePeer database_;
    CAuthPeer auth_;
    CWorldMaps maps_;
    CItemDefinitions itemDefinitions_;
    CServiceActors serviceActors_;
    CSkillDefinitions skillDefinitions_;
    CMonsterDefinitions monsterDefinitions_;
    CItemGroups itemGroups_;
    CQuestDefinitions quests_;
    CClientListener clientListener_{completionPort_, log_, config_, auth_, database_, maps_, itemDefinitions_,
                                    serviceActors_, skillDefinitions_, monsterDefinitions_, itemGroups_, GetTickCount, &quests_};
    StatusMetrics status_ = {};
    std::mutex noticesMutex_;
    std::deque<AuthNotice> notices_;
    std::int64_t shutdownRemainingMs_ = 0;
    HWND window_ = nullptr;
    HANDLE startupThread_ = nullptr;
    HANDLE shutdownThread_ = nullptr;
    HANDLE instanceMutex_ = nullptr;
    HANDLE stopping_ = nullptr;
    bool winsockStarted_ = false;
    bool closeAfterStop_ = false;
    bool showingStatus_ = false;
    bool shutdownGracePending_ = false;
    std::atomic<bool> running_{false};
    std::atomic<int> workerCount_{0};
    std::atomic<std::time_t> serverStarted_{0};
};

Application::~Application()
{
    if (stopping_) {
        SetEvent(stopping_);
    }
    waitLoop_.Stop();
    if (shutdownThread_) {
        WaitForSingleObject(shutdownThread_, INFINITE);
        CloseHandle(shutdownThread_);
    }
    if (startupThread_) {
        WaitForSingleObject(startupThread_, INFINITE);
        CloseHandle(startupThread_);
    }
    clientListener_.Close();
    auth_.Close();
    database_.Close();
    completionPort_.Close();
    if (stopping_) {
        CloseHandle(stopping_);
    }
    if (winsockStarted_) {
        WSACleanup();
    }
    if (instanceMutex_) {
        CloseHandle(instanceMutex_);
    }
}

int Application::Run(HINSTANCE instance, int show)
{
    WNDCLASSEXA windowType = {};
    windowType.cbSize = sizeof windowType;
    windowType.style = CS_HREDRAW | CS_VREDRAW;
    windowType.lpfnWndProc = WindowProc;
    windowType.hInstance = instance;
    windowType.hIcon = LoadIconA(nullptr, IDI_APPLICATION);
    windowType.hCursor = LoadCursorA(nullptr, IDC_ARROW);
    windowType.hbrBackground = GetSysColorBrush(COLOR_WINDOW);
    windowType.lpszClassName = windowClass;
    RegisterClassExA(&windowType);

    HMENU menu = CreateMenu();
    HMENU server = CreatePopupMenu();
    AppendMenuA(server, MF_STRING, flushLogCommand, "&Flush log");
    AppendMenuA(server, MF_STRING, stackDumpCommand, "Capture worker &stacks");
    AppendMenuA(server, MF_STRING, addWorkerCommand, "Add I/O &worker");
    AppendMenuA(server, MF_STRING, operatorNoticeCommand, "Operator &notice...");
    AppendMenuA(server, MF_STRING, protocolVersionCommand, "Protocol &version...");
    AppendMenuA(server, MF_STRING, stopServerCommand, "&Stop server");
    AppendMenuA(server, MF_SEPARATOR, 0, nullptr);
    AppendMenuA(server, MF_STRING, exitCommand, "E&xit");
    AppendMenuA(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(server), "&Server");
    HMENU view = CreatePopupMenu();
    AppendMenuA(view, MF_STRING, showStatusCommand, "&Server status");
    AppendMenuA(view, MF_STRING, showLogCommand, "&Activity log");
    AppendMenuA(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(view), "&View");
    window_ = CreateWindowExA(WS_EX_CLIENTEDGE | WS_EX_WINDOWEDGE, windowClass, windowTitle,
                              WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, 0, 800, 480, nullptr, menu, instance, this);
    if (!window_) {
        DestroyMenu(menu);
        return 0;
    }
    log_.SetWindow(window_);
    ShowWindow(window_, show);
    UpdateWindow(window_);

    stopping_ = CreateEventA(nullptr, TRUE, FALSE, nullptr);
    if (stopping_) {
        unsigned threadId = 0;
        startupThread_ = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, StartThread, this, 0, &threadId));
    }

    MSG message = {};
    while (GetMessageA(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageA(&message);
    }
    log_.Flush();
    return static_cast<int>(message.wParam);
}

LRESULT CALLBACK Application::WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_NCCREATE) {
        const auto* create = reinterpret_cast<const CREATESTRUCTA*>(lparam);
        SetWindowLongPtrA(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
    }
    auto* app = reinterpret_cast<Application*>(GetWindowLongPtrA(window, GWLP_USERDATA));
    switch (message) {
    case WM_COMMAND:
        if (wparam == exitCommand) {
            PostMessageA(window, WM_CLOSE, 0, 0);
            return 0;
        }
        if (app && wparam == flushLogCommand) {
            app->ShowLog();
            app->log_.Flush();
            app->log_.Add(CLog::Info, "Log Flushed");
            return 0;
        }
        if (app && wparam == addWorkerCommand) {
            const DWORD threadId = app->completionPort_.AddThread();
            const int count = threadId ? ++app->workerCount_ : app->workerCount_.load();
            app->ShowLog();
            app->log_.Add(CLog::Error, "Add thread count(%d) thread id(%x)", count, static_cast<unsigned>(threadId));
            return 0;
        }
        if (app && wparam == stackDumpCommand) {
            app->DumpWorkerStacks();
            return 0;
        }
        if (app && wparam == stopServerCommand) {
            app->BeginStop(lparam != 0);
            return 0;
        }
        if (app && wparam == operatorNoticeCommand) {
            DialogBoxParamA(GetModuleHandleA(nullptr), MAKEINTRESOURCEA(IDD_OPERATOR_NOTICE), window,
                            OperatorNoticeProc, reinterpret_cast<LPARAM>(app));
            return 0;
        }
        if (app && wparam == protocolVersionCommand) {
            DialogBoxParamA(GetModuleHandleA(nullptr), MAKEINTRESOURCEA(IDD_PROTOCOL_VERSION), window,
                            ProtocolVersionProc, reinterpret_cast<LPARAM>(app));
            return 0;
        }
        if (app && wparam == showLogCommand) {
            app->ShowLog();
            return 0;
        }
        if (app && wparam == showStatusCommand) {
            app->ShowStatus();
            return 0;
        }
        break;
    case WM_TIMER:
        if (app && wparam == statusTimer && app->showingStatus_) {
            app->RefreshStatus();
            return 0;
        }
        if (app && wparam == shutdownCountdownTimer) {
            app->AdvanceShutdownCountdown();
            return 0;
        }
        if (app && wparam == shutdownGraceTimer && app->shutdownGracePending_) {
            KillTimer(window, shutdownGraceTimer);
            app->shutdownGracePending_ = false;
            PostMessageA(window, WM_COMMAND, stopServerCommand, 0);
            return 0;
        }
        break;
    case authNoticesReady:
        if (app) {
            app->ApplyAuthNotices();
        }
        return 0;
    case shutdownFinished:
        if (app && app->shutdownThread_) {
            WaitForSingleObject(app->shutdownThread_, INFINITE);
            CloseHandle(app->shutdownThread_);
            app->shutdownThread_ = nullptr;
            if (app->closeAfterStop_) {
                PostMessageA(window, WM_CLOSE, 0, 0);
            }
        }
        return 0;
    case WM_PAINT:
        if (app) {
            if (app->showingStatus_) {
                PaintStatusScreen(window, app->status_);
            } else {
                app->log_.Paint(window);
            }
            return 0;
        }
        break;
    case WM_CLOSE:
        if (app && app->shutdownThread_) {
            app->closeAfterStop_ = true;
            return 0;
        }
        if (app && app->running_.load()) {
            const int answer = MessageBoxA(window, "Really shutdown the System?", "MainSvr", MB_YESNOCANCEL);
            if (answer == IDYES) {
                app->BeginStop(true);
                return 0;
            }
            if (answer == IDCANCEL) {
                return 0;
            }
        }
        if (app && app->stopping_) {
            SetEvent(app->stopping_);
            app->waitLoop_.Stop();
        }
        DestroyWindow(window);
        return 0;
    case WM_DESTROY:
        if (app) {
            app->log_.SetWindow(nullptr);
        }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(window, message, wparam, lparam);
}

INT_PTR CALLBACK Application::OperatorNoticeProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INITDIALOG) {
        SetWindowLongPtrA(dialog, DWLP_USER, lparam);
        return TRUE;
    }
    if (message != WM_COMMAND) {
        return FALSE;
    }
    auto* app = reinterpret_cast<Application*>(GetWindowLongPtrA(dialog, DWLP_USER));
    if (!app) {
        return FALSE;
    }
    switch (wparam) {
    case IDC_NOTICE_SHUTDOWN:
        EnableWindow(GetDlgItem(dialog, IDC_NOTICE_MINUTES),
                     IsDlgButtonChecked(dialog, IDC_NOTICE_SHUTDOWN) == BST_CHECKED);
        return TRUE;
    case IDOK: {
        if (IsDlgButtonChecked(dialog, IDC_NOTICE_SHUTDOWN) == BST_CHECKED) {
            const int minutes = static_cast<int>(GetDlgItemInt(dialog, IDC_NOTICE_MINUTES, nullptr, FALSE));
            if (minutes > 60) {
                MessageBoxA(dialog, "Shutdown Time Setting Error. (Max 60)", "Shutdown Error", MB_OK);
                return TRUE;
            }
            if (minutes <= 0) {
                app->CancelShutdownCountdown();
                EndDialog(dialog, IDOK);
                return TRUE;
            }
            if (app->CountdownAlreadyScheduled()) {
                EndDialog(dialog, IDOK);
                return TRUE;
            }
            app->ScheduleShutdown(minutes);
        }
        char text[511] = {};
        if (GetDlgItemTextA(dialog, IDC_NOTICE_TEXT, text, sizeof text)) {
            app->clientListener_.BroadcastNotice(text);
            if (app->config_.country == 1) {
                app->log_.Add(CLog::Normal, "[GM Command] Notice from Main : %s", text);
            }
        }
        EndDialog(dialog, IDOK);
        return TRUE;
    }
    case IDCANCEL:
        EndDialog(dialog, IDCANCEL);
        return TRUE;
    }
    return FALSE;
}

INT_PTR CALLBACK Application::ProtocolVersionProc(HWND dialog, UINT message, WPARAM wparam, LPARAM lparam)
{
    if (message == WM_INITDIALOG) {
        auto* app = reinterpret_cast<Application*>(lparam);
        SetWindowLongPtrA(dialog, DWLP_USER, lparam);
        SetDlgItemInt(dialog, IDC_PROTOCOL_SEED, app->clientListener_.ProtocolSeed(), TRUE);
        return TRUE;
    }
    if (message == WM_COMMAND && wparam == IDOK) {
        auto* app = reinterpret_cast<Application*>(GetWindowLongPtrA(dialog, DWLP_USER));
        BOOL translated = FALSE;
        const UINT seed = GetDlgItemInt(dialog, IDC_PROTOCOL_SEED, &translated, FALSE);
        if (app && translated && seed > 0 && seed <= static_cast<UINT>(std::numeric_limits<int>::max())) {
            app->clientListener_.SetProtocolSeed(static_cast<int>(seed));
            EndDialog(dialog, IDOK);
        }
        return TRUE;
    }
    return FALSE;
}

unsigned __stdcall Application::StartThread(void* parameter)
{
    return static_cast<Application*>(parameter)->Start();
}

unsigned __stdcall Application::StopThread(void* parameter)
{
    static_cast<Application*>(parameter)->Stop();
    return 0;
}

void Application::ShowLog()
{
    if (showingStatus_) {
        KillTimer(window_, statusTimer);
        showingStatus_ = false;
        InvalidateRect(window_, nullptr, TRUE);
    }
}

void Application::DumpWorkerStacks()
{
    ShowLog();
    log_.Add(CLog::Info, "Stack dump started");
    UpdateWindow(window_);
    wchar_t path[MAX_PATH] = {};
    const auto length = GetModuleFileNameW(nullptr, path, static_cast<DWORD>(sizeof path / sizeof path[0]));
    if (length && length < sizeof path / sizeof path[0]) {
        std::wstring directory(path, length);
        const auto separator = directory.find_last_of(L"\\/");
        if (separator != std::wstring::npos) {
            directory.resize(separator + 1);
            completionPort_.DumpWorkerStacks(directory, serverStarted_.load());
        }
    }
    log_.Add(CLog::Info, "Stack dump completed");
}

void Application::ShowStatus()
{
    KillTimer(window_, statusTimer);
    showingStatus_ = true;
    RefreshStatus();
    SetTimer(window_, statusTimer, statusInterval, nullptr);
}

void Application::RefreshStatus()
{
    const auto connections = clientListener_.Counts();
    status_ = {completionPort_.RunningThreads(), database_.PendingOutput(), auth_.PendingOutput(),
               connections.peak, connections.current, clientListener_.CurrencyChange()};
    InvalidateRect(window_, nullptr, TRUE);
}

void Application::QueueAuthNotice(AuthNotice notice)
{
    const std::lock_guard<std::mutex> lock(noticesMutex_);
    const bool wake = notices_.empty();
    notices_.push_back(std::move(notice));
    if (wake && !PostMessageA(window_, authNoticesReady, 0, 0)) {
        notices_.clear();
    }
}

void Application::ApplyAuthNotices()
{
    std::deque<AuthNotice> incoming;
    {
        const std::lock_guard<std::mutex> lock(noticesMutex_);
        incoming.swap(notices_);
    }
    for (const auto& notice : incoming) {
        ApplyAuthNotice(notice);
    }
}

void Application::ApplyAuthNotice(const AuthNotice& notice)
{
    if (notice.minutes == 0) {
        CancelShutdownCountdown();
        return;
    }
    if (notice.minutes > 0 && CountdownAlreadyScheduled()) {
        return;
    }
    if (!notice.text.empty()) {
        clientListener_.BroadcastNotice(notice.text.c_str());
        if (config_.country == 1) {
            log_.Add(CLog::Normal, "[GM Command] Notice from Auth : %s", notice.text.c_str());
        }
    }
    if (notice.minutes > 0) {
        ScheduleShutdown(notice.minutes);
    }
}

bool Application::CountdownAlreadyScheduled()
{
    if (shutdownRemainingMs_ == 0) {
        return false;
    }
    log_.Add(CLog::Info, "[Shutdown] Shutdown's already started. (%d min. remains)",
             static_cast<int>(shutdownRemainingMs_ / 60000));
    return true;
}

void Application::ScheduleShutdown(int minutes)
{
    shutdownRemainingMs_ = static_cast<std::int64_t>(minutes) * 60000;
    SetTimer(window_, shutdownCountdownTimer, countdownInterval, nullptr);
    log_.Add(CLog::Normal, "Shutdown's started. (%d min. remains)", minutes);
}

void Application::CancelShutdownCountdown()
{
    if (shutdownRemainingMs_ != 0) {
        KillTimer(window_, shutdownCountdownTimer);
        shutdownRemainingMs_ = 0;
        log_.Add(CLog::Normal, "Shutdown's canceled.");
    }
}

void Application::AdvanceShutdownCountdown()
{
    if (shutdownRemainingMs_ == 0) {
        return;
    }
    shutdownRemainingMs_ -= countdownInterval;
    if (shutdownRemainingMs_ <= 0) {
        KillTimer(window_, shutdownCountdownTimer);
        shutdownRemainingMs_ = 0;
        shutdownGracePending_ = SetTimer(window_, shutdownGraceTimer, shutdownGraceInterval, nullptr) != 0;
        clientListener_.BroadcastServerStopping();
        log_.Add(CLog::Info, "[Shutdown] Server is closed right now!");
        return;
    }
    const auto minutes = static_cast<int>(shutdownRemainingMs_ / 60000);
    const auto seconds = static_cast<int>((shutdownRemainingMs_ % 60000) / 1000);
    if (minutes == 0) {
        clientListener_.BroadcastShutdownCountdown(protocol::CountdownUnit::Seconds, static_cast<std::uint8_t>(seconds));
        log_.Add(CLog::Info, "[Shutdown] Server will be closed after %d sec", seconds);
    } else if (seconds == 0) {
        clientListener_.BroadcastShutdownCountdown(protocol::CountdownUnit::Minutes, static_cast<std::uint8_t>(minutes));
        log_.Add(CLog::Info, "[Shutdown] Server will be closed after %d min", minutes);
    }
}

void Application::BeginStop(bool close)
{
    if (!running_.exchange(false)) {
        return;
    }
    closeAfterStop_ = close;
    shutdownThread_ = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, StopThread, this, 0, nullptr));
    if (!shutdownThread_) {
        running_.store(true);
    } else {
        ShowLog();
    }
}

void Application::Stop()
{
    log_.Add(CLog::Normal, "Shutdown started");
    log_.Flush();
    clientListener_.Stop();
    Sleep(1000);
    auth_.Stop(stopping_);
    database_.Stop(stopping_);
    waitLoop_.Stop();
    WaitForSingleObject(startupThread_, INFINITE);
    clientListener_.Close();
    completionPort_.Close();
    config_.Close();
    log_.Add(CLog::Normal, "Shutdown completed");
    PostMessageA(window_, shutdownFinished, 0, 0);
}

unsigned Application::Start()
{
    char path[MAX_PATH + 1] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string modulePath(path);
    std::replace(modulePath.begin(), modulePath.end(), '\\', '/');
    const std::string mutexName = "Global\\" + modulePath;
    instanceMutex_ = CreateMutexA(nullptr, FALSE, mutexName.c_str());
    if (GetLastError()) {
        log_.Add(CLog::Info, "Another Server is running");
        return 0;
    }

    log_.Add(CLog::Normal, "Server started");
    WSADATA data = {};
    const int error = WSAStartup(MAKEWORD(2, 2), &data);
    if (error) {
        log_.Add(CLog::Error, "WSAStartup error 0x%x", static_cast<unsigned>(error));
        return 0;
    }
    winsockStarted_ = true;
    const bool configured = config_.Open(window_, log_);
    workerCount_.store(config_.numberOfThreads);
    if (!configured) {
        return 0;
    }

    const auto started = std::time(nullptr);
    serverStarted_.store(started);
    clientListener_.SeedHandshake(static_cast<std::uint32_t>(started));
    completionPort_.Open(config_.numberOfThreads);
    if (!database_.Start(completionPort_, config_, log_, stopping_)) {
        return 0;
    }
    database_.Monitor(window_, stopServerCommand);
    if (!auth_.Start(completionPort_, config_, log_, stopping_)) {
        return 0;
    }
    auth_.Monitor(waitLoop_,
        [this](AuthNotice notice) { QueueAuthNotice(std::move(notice)); },
        [this](const AuthLoginResult& result) { clientListener_.OnAuthLogin(result); },
        [this] { clientListener_.OnAuthUnavailable(); },
        [this] { clientListener_.OnAuthRegistered(); },
        [this](std::uint32_t sessionId) { clientListener_.OnAuthKick(sessionId); },
        [this](const protocol::SponsorEventReply& reply) { clientListener_.OnSponsorEventReply(reply); },
        [this](const protocol::AuthRewardDelivery& reward) { clientListener_.OnAuthReward(reward); });

    if (!objects_.OpenStartupFiles(log_, config_.map, maps_, itemDefinitions_, serviceActors_, skillDefinitions_,
                                  monsterDefinitions_, itemGroups_, config_, &quests_)) {
        return 0;
    }

    clientListener_.Open(config_.port, waitLoop_);
    if (!database_.InitializeCastleState(stopping_, [this](const GuildSnapshot& guild) {
            return clientListener_.InstallCastleGuild(guild);
        }) || !database_.InitializeWarState(stopping_)) {
        return 0;
    }

    // The optional security startup paths must finish before those configurations can become ready.
    if (config_.systemFlags & (0x2000u | 0x4000u)) {
        return 0;
    }
    clientListener_.SetProtocolSeed(config_.protocolSeed ? config_.protocolSeed : defaultClientVersionSeed);
    if (config_.protocolSeed) {
        log_.Add(CLog::Normal, "Seed is %d", config_.protocolSeed);
    }
    const std::time_t koreanStamp = static_cast<std::time_t>(config_.timeStamp) + 9 * 60 * 60;
    std::tm date = {};
    if (gmtime_s(&date, &koreanStamp) != 0) {
        return 0;
    }
    log_.Add(CLog::Normal, "Server is ready on port %d (time stamp: %02d/%02d/%02d %02d:%02d:%02d (KR))",
             config_.port, date.tm_year % 100, date.tm_mon + 1, date.tm_mday,
             date.tm_hour, date.tm_min, date.tm_sec);
    log_.Flush();
    running_.store(true);
    CDatabasePeer::DispatchCallbacks callbacks;
    callbacks.playerRename = [this](const protocol::PlayerRenameReply& reply) { clientListener_.OnDbPlayerRename(reply); };
    callbacks.guildRename = [this](const protocol::GuildRenameReply& reply) { clientListener_.OnDbGuildRename(reply); };
    callbacks.sponsor = [this](const protocol::SponsorEventReply& reply) { clientListener_.OnSponsorEventReply(reply); };
    callbacks.roster = [this](const DbCharacterRoster& roster) { clientListener_.OnDbCharacterRoster(roster); };
    callbacks.characterCreation = [this](const protocol::CharacterCreationResult& result) {
        clientListener_.OnDbCharacterCreation(result);
    };
    callbacks.characterLoad = [this](const DbCharacterLoadResult& result) { clientListener_.OnDbCharacterLoad(result); };
    callbacks.savedDestinations = [this](DbSavedDestinations result) { clientListener_.OnDbSavedDestinations(std::move(result)); };
    callbacks.savedDestinationCreate = [this](const DbSavedDestinationCreateResult& result) {
        clientListener_.OnDbSavedDestinationCreateResult(result);
    };
    callbacks.rosterMutation = [this](const protocol::RosterMutationResult& result) { clientListener_.OnDbRosterMutation(result); };
    callbacks.mailbox = [this](const DbMailboxReply& result) { clientListener_.OnDbMailboxReply(result); };
    callbacks.friendRoster = [this](const DbFriendRoster& result) { clientListener_.OnDbFriendRoster(result); };
    callbacks.friendLookup = [this](const DbFriendLookup& result) { clientListener_.OnDbFriendLookup(result); };
    callbacks.shortcut = [this](const DbShortcutReply& reply) { clientListener_.OnDbShortcutReply(reply); };
    callbacks.guildInvitation = [this](const protocol::GuildInvitationReply& reply) { clientListener_.OnDbGuildInvitation(reply); };
    callbacks.guildCreationCooldown = [this](const protocol::GuildCreationCooldownReply& reply) {
        clientListener_.OnDbGuildCreationCooldown(reply);
    };
    callbacks.guildCreationName = [this](const protocol::GuildCreationNameReply& reply) {
        clientListener_.OnDbGuildCreationName(reply);
    };
    database_.StartDispatch(std::move(callbacks));
    clientListener_.EnableSessions();
    waitLoop_.Run();
    return 0;
}

} // namespace
} // namespace mainsvrt

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show)
{
    mainsvrt::Application app;
    return app.Run(instance, show);
}
