# Local operator notices and shutdown

Menu command 32791 opens dialog resource 130 at `0x434C33`. The original callback at `0x434ED0` matches the fingerprinted Clean Repack PE. Resource 130 defines text control 1001, duration control 1002, and shutdown checkbox 1003. The duration is blank and disabled at open. The checkbox handler enables or disables it at `0x435118`.

Execute reads up to 510 notice bytes. A selected shutdown checkbox reads the unsigned duration at `0x434FB9`. A value above 60 opens the error at `0x434FDE` and leaves Notice open. A positive allowed value arms the common ten-second timer and logs the start at `0x435041` and `0x435053`. An already armed timer yields an informational line at `0x435013` and closes Notice. Zero cancels an armed timer at `0x43506F` and skips the notice text. The Cancel button closes without applying the inputs at `0x4350E5`.

An unchecked Execute leaves shutdown scheduling alone. Nonempty local text reaches the player notice broadcast at `0x4350A7` and logs for country 1 at `0x4350C4`. When local Execute starts a timer and also carries text, it logs the start before the text. Auth has the reverse order on its own start path. The two entry points refer to the same timer and remaining time.

The matching original fixture verified the disabled duration, the max-60 error retaining Notice, Cancel discarding the input, standalone country-1 text, and the local start-then-text log order. Auth zero canceled the local timer, and local zero canceled an Auth timer, omitting the local text. The case then completed ordinary peer and client shutdown.

Run `Compare-Bootstrap.ps1 -IncludeOperatorNotice -CasePattern running-operator-notice` with the standard executable arguments. Scheduling before readiness remains open.

The rebuild uses a distinct dialog layout and the existing countdown for both entry points. It preserves the start and text order and uses the shared character broadcast path. Debug and Release Win32 C++ and resource compilation passed. The rebuilt dialog and timer trace awaits an executable runtime comparison. [Live notice delivery](AUTH_NOTICES.md#character-delivery)
