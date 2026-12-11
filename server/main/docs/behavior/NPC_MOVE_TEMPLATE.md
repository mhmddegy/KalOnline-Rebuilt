# NPC move-template admission

The configured `move` value no longer causes the rebuilt loader to discard kinds 1 and 2. The supplied configuration contains 187 kind-1 and 29 kind-2 placement records, all using move=1 templates. Country and map placement checks still apply. The original factory, timer callbacks and byte-matched evidence are documented in [the prerequisites](../reverse/NPC_MOVE_TEMPLATE_PREREQUISITES.md).

On 2026-12-04, `Compare-Bootstrap.ps1 -VerifyNpcMoveTemplate -CasePattern running-client-npc-interaction` passed on the matching Original, Debug and Release images. The entered client observed both kinds at their authored positions, received no movement frames during three idle seconds, and received their HTML pages; normal keepalives were allowed. The [normalized trace](../../tests/parity/traces/npc-move-template.txt) SHA-256 is `04F0CE0FCF7B1CBA28BB9B9DBB64F4A7209B90B99954CC816DF14E52E022BD3A`. The image SHA-256 values were Original `D7CDC970F301EA7E23F8C52697DCF881A40C08B270FCAFA2DBE2B89314316DF4`, Debug `65F9DCBEDDF2312C7DDECB6BD76F5D1C5FF2234AD045747AB63A3A23DDB97126` and Release `590DFCA4FB01150ECAF48CE4455DE9BDAD38831BDE301E250BBF457F8EE810D4`.

This bounded idle scenario does not establish behavior after longer delays or other triggers. Other kinds with nonzero move, movement-triggering paths and commerce remain open.
