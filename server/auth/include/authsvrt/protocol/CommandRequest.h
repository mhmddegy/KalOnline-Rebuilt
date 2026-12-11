#pragma once

#include <cstdint>
#include <string>

namespace authsvrt { namespace protocol {

enum class Command {
    Unknown, Login, InsertUser, RequestPassword, ChangePassword, SetDelete, SetBlock,
    SetPermit, SetType, RegisterCompany, DeleteCompany, RegisterIp, ChangeIp,
    ServerStatus, ResetServer
};

struct CommandRequest {
    std::uint32_t key;
    Command command;
    // Arguments borrow the mutable command line through the synchronous handler call.
    char* arguments[4];
};

CommandRequest ParseCommand(char* line);
std::string CommandReply(std::uint32_t key, const char* body);

} } // namespace authsvrt::protocol
