# Phase 18 → Phase 23 Integration Contract
## Arcade Challenge Contracts & Challenge Generator (Backend Contract Only)

> **Phase 18 Rule:** Zero WebUI / HTML / CSS / JS / `web_companion.h` changes are made in Phase 18.
> All validated contract templates, generator logic, anti-farming guards, isolated NVS storage (`"cnt_v1"`), and fixed-buffer JSON serializers are complete in `contracts/` for **Phase 23** frontend integration.

---

## 1. Objective Templates & Difficulty Economy

| Objective ID | Name | Measurable Condition | Allowed Games & Modifiers |
|---|---|---|---|
| `0` | `Score Target` | `score >= targetVal` | Score-ascending games (`0..6, 8..10`), Classic |
| `1` | `Reflex Speed` | `0 < score <= targetVal` ms | `Reaction Test (7)` ONLY, Classic ONLY |
| `2` | `Clean Victory` | `won == true` | Win-capable games (`Pong`, `Breakout`, `Tennis 1P`, `Reaction`) |
| `3` | `Modifier Trial` | `score >= targetVal` under `requiredMod` | Strictly validated against `allowedModMaskForGame(g)` (never Boss Rush) |
| `4` | `Limited Tries` | Meet target within `maxAttempts` (`2..3`) | Every start/restart consumes an attempt; exhausting expires contract |

- **Difficulty Economy:** `Standard` = **30 XP**, `Veteran` = **50 XP**, `Master` = **75 XP** (aligned with Daily Missions 25–45 XP and Arcade Cups 45–75 XP; zero new currency).

---

## 2. Proposed Phase 23 REST Endpoints (Not Yet Wired in `web_companion.h`)

1. **`GET /api/contracts`**
   - Calls `contracts.formatContractsJson(buf, 768)` (fixed buffer, zero heap):
     `{"v":1,"done":3,"mst":1,"act":2,"slots":[{"id":4,"g":0,"gName":"Flappy Bird","obj":0,"oName":"Score Target","diff":0,"dName":"Standard","mod":0,"mName":"Classic","tgt":5,"best":0,"xp":30,"att":0,"maxA":0,"st":"ACTIVE"}, ...]}`
2. **`GET /api/contracts/refresh`** (Device-First `rejectIfBusy(false)` guarded)
   - Calls `contracts.refreshBoard(millis(), false)`.
3. **`GET /api/contracts/launch?s=0..2`** (Device-First `rejectIfBusy(false)` guarded)
   - Launches slot `s`'s `gameId` with its validated `requiredMod`.
4. **Homepage Placement Rule for Phase 23:**
   - Render inside **Section 4 (`#sec-arcade`, Arcade Gallery)** alongside Championships & Ghost Rival without altering immutable sections `1..6`.
