# Project Status & Parity Checklist

This document gives an honest, up-to-date overview of what currently compiles, what has been tested, and what remains open across all four components of `KalOnline-Rebuilt`.

## How to Read This Status
- `[x]` The specific feature or bounded test described exists and passed. A checked item does **not** guarantee the entire subsystem has 100% 1:1 original parity.
- `[ ]` Work remains, is partial/guarded, or still needs full end-to-end verification.

---

## Component Summary

| Component | Build Status (`Win32 Debug & Release`) | Current State |
| --- | --- | --- |
| **MainSvrT** (`server/main`) | Clean build + `MainSvrT.ConfigTests` | Substantial playable world flows; remaining skills, NPC/quest edge cases, siege, and seal-boss completion open. |
| **AuthSvrT** (`server/auth`) | Clean build + `AuthSvrT.ConfigTests` | Standalone Win32 server with login, logout/relogin, status, command & peer foundations; Auth14 reward relay & billing/error audit open. |
| **DBSvrT** (`server/data`) | Clean build | Broad SQL-backed character, item, skill, buff, quest, storage, guild, and mail handlers; concurrency/error edge cases open. |
| **Game Engine** (`client/engine`) | Clean build (`ROAM`, `China`, `Unzip`) | Working Win32 Direct3D 9 client tested in-game; broader world/class compatibility and clean baseline audit open. |

---

## 1. MainSvrT (`server/main`) — Game World Server

### Startup, Configuration & Entry
- [x] Native Win32 C++ server project (`Debug|Win32` and `Release|Win32`) with configuration, logging, IOCP worker/timer loop, startup, and graceful shutdown.
- [x] Login, character roster, creation/deletion/restore, character selection, world entry, and movement paths work in-game and in loopback/SQL tests.
- [x] Map and authored game data (`InitItem`, `InitMonster`, `InitNPC`, quests, skills) load cleanly for verified datasets.
- [ ] Complete startup/error, reconnect, shutdown, and malformed-input coverage across all configurations and authored datasets.
- [ ] Run a fresh, documented end-to-end test suite exercising `AuthSvrT` + `DBSvrT` + `MainSvrT` + rebuilt `Engine` together on a clean database.

### NPCs & Quests — Partial
- [x] Static NPC kinds `1`, `2`, `4`, `7`, and `8` have bounded spawn/page-request coverage; merchant buy/sell and selected quest flows are implemented and tested.
- [x] Selected quest loading, state persistence, item requirements/rewards, teleport, and progression flows pass focused tests.
- [ ] Finish NPC behavior across all authored kinds and actions (kind-7 state changes, siege NPCs, summons, movement, and full authored-map scenarios).
- [ ] Implement and verify remaining quest conditions/actions, multi-step chains, failure paths, and edge cases.

### Monsters, World & Events — Partial
- [x] Monsters spawn, roam, acquire targets, chase, attack, die, and grant EXP/loot in-game and in unit/SQL fixtures.
- [x] Selected AI3 multi-skill monsters (skills 17–20), AI4 (29/30), AI5 (skill 37), Monster 314 egg/larva family initial hatch lifecycle (`ClientMonsterEgg.cpp` / `MONSTER_314_EGG.md`), and staged seal-event boss summon/skill ordering (including bounded direct PK overrun for Seal Boss 213 in `SEAL_BOSS_PK_OVERRUN.md`) are implemented.
- [ ] Complete remaining monster AI/race/skill combinations, aggro/ownership edge cases, and full authored-map encounters.
- [ ] Complete the full eight-seal event lifecycle, remaining monster 314 egg/larva/owner edge cases, boss combat, rewards, and failure handling.

### Player Skills & Combat — Partial
- [x] Knight, Mage, and Archer have substantial implemented casts, passives/modifiers, damage, healing, and buff paths tested in-game and in fixtures.
- [x] Verified examples include Knight Upper Smash, Infernal, Dash, Shield Attack, Sacrifice, chants; Mage Healing, Aura Defense, Purge, Spirit Blast, Fire, and Thunder Lightning (`class 1, index 42`); Archer Shot, Flame Arrow, stun, and poison.
- [ ] Audit every supplied class/skill/rank (including Thief and missing skills/effects), equipment gates, modifiers, stacking/expiry, cooldowns, and PvP/PK edge cases.

### Items, Equipment & Economy — Partial
- [x] Ground item drop/pickup, equipment wear/unwear, 5-slot armor, shields/two-hand weapons, ornaments, gear prefixes, storage, player trade, private shops, mailbox, and crafting/enforcing have implemented and tested flows.
- [ ] Finish remaining item types/modifiers, rare outcomes, failure/concurrency guards, and full cold-reload verification across all edge cases.

### Social Systems — Partial
- [x] Party membership/EXP/loot, friends list, basic guild/alliance operations, chat, mentoring, cocoon growth & skills (including GroundSplinter `70`, DiamondClow `72`, Lightning Blast, Tempest, and ShadowFang), paid chat, and cooking have implemented/tested paths.
- [ ] Finish remaining guild/alliance management, dynamic castle/war/siege state, natural buff/guild expiry, remaining Cocoon species/abilities (such as Phoenix), and concurrency cases.

---

## 2. AuthSvrT (`server/auth`) — Authentication Server

- [x] Standalone Win32 GUI/service project with `CAuthConfig`, Event/System flags, SubNet/CmdSubNet matching, IOCP networking, and HKLM/DES/ODBC database login.
- [x] Ordinary and extended login, logout/relogin, packet framing, server status, command server, and Billing/Netmarble socket foundations implemented and tested.
- [ ] Complete remaining game/command and legacy password-request paths, full Billing/Netmarble integration, crash/minidump parity, and concurrency races.
- [ ] Implement the `Auth14` path for `MainSvrT` opcodes `15`/`17` reward delivery (currently `MainSvrT` tests use a relay for this flow).

---

## 3. DBSvrT (`server/data`) — Persistence Server

- [x] Standalone Win32 GUI/service project with `CDBConfig`, pooled ODBC `CDB`/`CDBConnect`, and SQL-backed character, item, skill, buff, quest, storage, guild/alliance, and mail handlers.
- [x] Operation-local statement ownership verified for key handlers (storage, Money/CurEnd, prefix/charm/protect updates, skill/specialty reset, guild secession, `LOG_DB` audits).
- [ ] Complete remaining opcodes, SQL error/rollback handling, concurrency/contention stress tests, and resolve documented `Data17`/`Data19`/`Data21` short-clear audit-byte differences.

---

## 4. Game Engine (`client/engine`) — Windows Client

- [x] Native Win32 Direct3D 9 source builds cleanly in `Release|Win32` (`engine.exe` + `China.dll`) and `Debug|Win32` (`engined.exe` + `ChinaD.dll`).
- [x] Tested in-game for server selection, character creation/selection, world entry, UI/HUD resizing, transparent cursors, high-FPS animation smoothing, mail indicator/body reading, D24X8 depth buffer precision, floating battle damage/avoidance/critical indicators, overhead HP/MP bars, concurrent client startup, and opt-in ground equipment models (`SHOWGROUNDEQUIPMENT=1`).
- [ ] Complete full gameplay verification across all maps, NPCs, monsters, quests, skills, and classes (including Thief behavior parity).
- [ ] Clean up legacy third-party static dependencies where practical and document exact runtime prerequisites cleanly.
