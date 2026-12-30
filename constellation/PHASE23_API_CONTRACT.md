# Phase 19 → Phase 23 Integration Contract
## Constellation System (Backend Contract Only)

> **Phase 19 Rule:** Zero WebUI / HTML / CSS / JS / `web_companion.h` changes are made in Phase 19.
> All 12 interconnected DAG milestone nodes, cycle validation, reversible build choices, reset cooldown rules, isolated `"cst_v1"` NVS storage, and paginated JSON serializers are complete in `constellation/` for **Phase 23** frontend integration.

---

## 1. Node Data Structure & Categories

- **Categories (`0..5`):** `0` Arcade · `1` Exploration · `2` Bond · `3` Evolution · `4` Legacy · `5` Special
- **Node JSON Entry:**
  `{"id":0,"code":"CST-01","n":"First Spark","cat":3,"pA":-1,"pB":-1,"grp":0,"xp":25,"x":14,"y":26,"unl":true,"day":20261230}`
  - `pA` / `pB`: Prerequisite star IDs (`-1` if none); guaranteed acyclic DAG (`validateConstellationGraph()`).
  - `grp`: `0` permanent passive star · `1` Action Choice Pair (`Star 5` vs `Star 6`) · `2` Spirit Choice Pair (`Star 7` vs `Star 8`).
  - `x`, `y`: Normalized 128×64 star-map layout coordinates reusable as an interactive SVG/Canvas star map in Phase 23.

---

## 2. Branch Selection & Reset Rules

- **Pair 0 (`chA`):** `0` None · `1` Star 5 (*Tactician's Star*) · `2` Star 6 (*Rift Voyager*) — requires chosen star to be unlocked.
- **Pair 1 (`chS`):** `0` None · `1` Star 7 (*Harmonic Soul*) · `2` Star 8 (*Ascendant Core*) — requires chosen star to be unlocked.
- **Reset Rules (`resetBuild`):** Clears ONLY `chA` and `chS` back to `0`; enforces a `60s` cooldown and increments `rst`; **never** clears `unlockedMask`, `unlockDay[]`, or `rewardClaimMask` (zero reward farming!).

---

## 3. Proposed Phase 23 REST Endpoints (Not Yet Wired in `web_companion.h`)

1. **`GET /api/constellation?off=0|6&lim=6`**
   - Calls `constellation.formatConstellationJson(buf, 896, off, 6)` (fixed buffer, zero heap, 2 pages of 6 stars).
2. **`GET /api/constellation/branch?p=0|1&c=0..2`** (Device-First `rejectIfBusy(false)` guarded)
   - Calls `constellation.selectBranch(p, c, millis())`.
3. **`GET /api/constellation/reset`** (Device-First `rejectIfBusy(false)` guarded)
   - Calls `constellation.resetBuild(millis(), false)`.
4. **Homepage Placement Rule for Phase 23:**
   - Render inside **Section 6 (`#sec-progress`, alongside Evolution Ascension & Mastery)** without altering immutable homepage order `1..6`.
