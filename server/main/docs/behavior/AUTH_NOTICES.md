# Auth administrative notices

Auth opcode 12 enters `CAuthSocket::Process` at `0x401B0A` and reads a signed 32-bit little-endian minute value followed by a NUL-terminated ANSI message. A negative value with text takes the standalone notice branch at `0x401B31`. A positive value arms a shutdown unless one is active. The positive path writes the optional notice at `0x401BDC` and logs the start at `0x401C34`. Both notice branches log the message for country 1. An empty message is silent. Zero cancels an active countdown at `0x401B76` and logs its cancellation at `0x401B8B`.

The countdown starts timer 2 at `0x401C22` with a 10-second interval. The window handler at `0x434C92` subtracts each tick. At expiry it kills timer 2 and sets timer 3 for two seconds at `0x434D45`. Timer 3 posts stop command 32777 with a zero parameter at `0x434D91`, which keeps the admin window open through shutdown.

The matching original logged a standalone notice and a scheduled notice with `Country = 1`. A second start while armed, an empty standalone notice, and cancellation with no active timer added no normal log rows. In a separate one-minute run the first Auth close frame arrived at 63,036 ms. This includes the minute countdown, two-second grace period, and one-second normal shutdown delay. The fixture held Auth open, checked that DB close followed it, and closed the retained admin window.

Both rebuilds match the normal notice and cancellation logs for countries 0 and 1. The Auth completion handler validates the terminated text within the frame and posts the notice to the window thread. That thread applies the notices in order and owns both shutdown timers.

The one-minute differential measured the first Auth close at 63,083 ms for the original, 63,041 ms for Debug, and 63,039 ms for Release. All three reset the idle client, waited for Auth EOF before sending DB close, retained the admin window, and exited with code 0 after WM_CLOSE.

The original idle socket received two row-zero `03 00 A9` frames from the independent calendar keepalive at `0x47E7BF`. The shutdown fixture records the frames separately from the eventual reset and peer teardown. The [calendar follow-up](CLIENT_KEEPALIVE.md) verified those probes in Debug. Release countdown verification after the calendar change and the effects of extremely large countdown values remain open.

## Character delivery

The notice handler broadcasts the nonempty text as opcode 15. `CPlayer::WriteAll` at `0x450910` walks the characters registered at load by `CPlayer::Add` at `0x452577`. Both loaded and entered characters are members of that registry. Each socket encodes its copy on the socket's send row.

The countdown publishes opcode 68 at the whole-minute boundary and below one minute. Its payload is the unit byte followed by the count. Expiry sends opcode 67 with message 2 at `0x434D54`. Debug and Release loopback tests exercised both notice recipients, prelogin exclusion, both countdown formats, and the final message through the production broadcast path. The new executable comparison remains deferred.
