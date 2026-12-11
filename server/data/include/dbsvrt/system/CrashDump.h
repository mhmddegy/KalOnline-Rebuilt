#pragma once

struct _EXCEPTION_POINTERS;

namespace dbsvrt { namespace system {

class CrashDump {
public:
    static void Install();
    static void WriteExceptionDump(_EXCEPTION_POINTERS* exceptionInfo);
    static void WriteCurrentDump();
    static void EBreak();
    static void SecurityHandler();
};

} } // namespace dbsvrt::system
