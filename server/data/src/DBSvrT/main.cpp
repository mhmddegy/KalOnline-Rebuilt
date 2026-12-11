// DBSvrT uses fixed-width compatibility aliases from compat/Types.h:
// u8/i8 = 8-bit byte, u16/i16 = 16-bit word, u32/i32 = 32-bit dword,
// u64/i64 = 64-bit qword. Recovered original packet format letters:
// b = u8, w = u16, d = i32/u32 dword, I = i64/u64 qword,
// s = null-terminated char string pointer, m = raw byte block plus length.
// No confirmed DB-server opcode currently uses f; treat it as pending IDA proof.
#include "dbsvrt/app/Application.h"

int main(int argc, char** argv)
{
    dbsvrt::app::Application app;
    return app.Run(argc, argv);
}
