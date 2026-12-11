#pragma once

#include <windows.h>

#include <ctime>
#include <string>
#include <vector>

namespace mainsvrt {

struct StackDumpWorker {
    HANDLE handle;
    DWORD id;
};

// The caller retains the duplicated handles for the duration of the capture.
bool WriteStackDump(const std::wstring& directory, std::time_t serverStarted,
                    const std::vector<StackDumpWorker>& workers);

} // namespace mainsvrt
