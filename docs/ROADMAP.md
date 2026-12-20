# Roadmap & Open Contributor Tasks

Now that all four components compile cleanly from native C++ source, community contributions are focused on **completing missing 2006-era gameplay subsystems**, **cross-server interoperability**, and **verification**.

Check **[STATUS.md](../STATUS.md)** for the detailed checklist. Below are the top areas where contributors can jump in immediately:

---

## High-Priority Interoperability & Core Gaps

1. **AuthSvrT ↔ MainSvrT Reward Relay (`Auth14`)**
   - `MainSvrT` opcodes `15`/`17` expect an `Auth14` path from `AuthSvrT` (currently exercised in `MainSvrT` tests via a scripted relay).
   - Implementing native `Auth14` reward delivery in `server/auth` closes a major real-stack gap.

2. **Full 4-Process End-to-End Test Suite**
   - Documented reproducible integration run connecting rebuilt `AuthSvrT` + `DBSvrT` + `MainSvrT` + `Engine` against a clean disposable SQL database.

3. **MainSvrT World & Event Completion**
   - **Monster 314 Egg / Larva Lifecycle**: Initial hatching and larva spawning are implemented; finish broader egg, owner-tracking, and edge-case coverage.
   - **Eight-Seal Event & Boss Lifecycle**: Complete the 8th activation, boss combat phases, rewards, and failure/reset paths.
   - **Castle / Siege & Dynamic Guild War**: Complete siege NPCs, gates, flags, and dynamic war state.

4. **Player Classes & Skills Audit**
   - Audit every skill and rank across Knight, Mage, Archer, and **Thief** (both `server/main` and `client/engine` behavior alignment).
   - Verify cooldowns, stacking/expiry, PvP/PK rules, and failure paths.

5. **NPC & Quest Coverage**
   - Complete remaining NPC kinds/actions (kind-7 state transitions, summons, NPC movement) and multi-step quest conditions/actions.

6. **DBSvrT Concurrency & Edge-Case Audit**
   - Stress test pooled `CDB` / `CDBConnect` lifetimes under concurrent socket traffic.
   - Audit SQL error/rollback paths and resolve documented `Data17`/`Data19`/`Data21` short-clear audit-byte edge cases.

---

## Good First Issues for New Contributors

- **Unit Tests (`server/data`)**: `server/data` currently has no dedicated `DBSvrT.ConfigTests` console test project (unlike `AuthSvrT` and `MainSvrT`). Adding `CConfig`, `CIOBuffer`, and packet-codec unit tests for `DBSvrT` is a great self-contained PR.
- **Documentation & Behavior Notes**: Document any packet opcode, config key, or SQL stored-procedure schema you verify during local testing.
- **Engine Legacy Dependency Modernization**: Replace legacy binary static libraries (`ijl15l.lib`, `HShieldVista32` stubs) or compiler warnings cleanly without breaking client compatibility.
- **Bug Fixes & Quality-of-Life**: Reproduce gameplay bugs in-game, open an issue with clear steps, and submit focused fixes.
