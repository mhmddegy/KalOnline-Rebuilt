#pragma once

#include <cstddef>

namespace authsvrt { namespace auth {

void EncodePassword(unsigned char* bytes, std::size_t length);
void DecodePassword(unsigned char* bytes, std::size_t length);

} } // namespace authsvrt::auth
