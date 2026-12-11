#pragma once

namespace authsvrt { namespace compat {

void DesKeyInit(char* password);
int DesWriteBlockEx(void* buffer, int length);
int DesReadBlockEx(void* buffer, int length);

} } // namespace authsvrt::compat
