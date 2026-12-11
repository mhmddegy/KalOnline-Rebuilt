#include "authsvrt/protocol/CommandRequest.h"

#include <cstdlib>
#include <cstring>

namespace authsvrt { namespace protocol {
namespace {

struct Rule {
    const char* name;
    Command command;
    int arguments;
    int splits;
};

constexpr Rule kRules[]{
    {"login", Command::Login, 2, 1},
    {"insertuser", Command::InsertUser, 3, 2},
    {"requestpwd", Command::RequestPassword, 1, 1},
    {"changepwd", Command::ChangePassword, 2, 1},
    {"setdelete", Command::SetDelete, 2, 1},
    {"setblock", Command::SetBlock, 2, 1},
    {"setpermit", Command::SetPermit, 2, 1},
    {"settype", Command::SetType, 2, 1},
    {"registerco", Command::RegisterCompany, 1, 0},
    {"deleteco", Command::DeleteCompany, 1, 0},
    {"registerip", Command::RegisterIp, 3, 2},
    {"changeip", Command::ChangeIp, 4, 3},
    {"serverstatus", Command::ServerStatus, 0, 0},
    {"resetserver", Command::ResetServer, 1, 1}
};

char* SplitAtSpace(char* token)
{
    char* end = token + std::strcspn(token, " ");
    if (*end != '\0') *end++ = '\0';
    return end;
}

} // namespace

CommandRequest ParseCommand(char* line)
{
    char* command;
    CommandRequest result{static_cast<std::uint32_t>(std::strtoul(line, &command, 16)), Command::Unknown, {}};
    command += std::strspn(command, " ");
    char* argument = SplitAtSpace(command);
    for (const auto& rule : kRules) {
        const int comparison = rule.command == Command::ResetServer
            ? std::strcmp(command, rule.name)
            : _stricmp(command, rule.name);
        if (comparison != 0) continue;

        result.command = rule.command;
        for (int index = 0; index < rule.arguments; ++index) {
            result.arguments[index] = argument;
            if (index < rule.splits) argument = SplitAtSpace(argument);
        }
        break;
    }
    return result;
}

std::string CommandReply(std::uint32_t key, const char* body)
{
    constexpr char digits[] = "0123456789ABCDEF";
    char prefix[9];
    for (int index = 7; index >= 0; --index) {
        prefix[index] = digits[key & 0xF];
        key >>= 4;
    }
    prefix[8] = ' ';
    std::string reply(prefix, sizeof(prefix));
    reply += body;
    reply += "\r\n";
    return reply;
}

} } // namespace authsvrt::protocol
