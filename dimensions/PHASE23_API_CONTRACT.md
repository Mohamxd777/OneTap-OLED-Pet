# Phase 16 → Phase 23 Integration Contract
## Secret Dimensions (Backend Contract Only)

> **Phase 16 Rule:** Zero WebUI / HTML / CSS / JS / `web_companion.h` changes are made in Phase 16.
> All firmware unlock rules, isolated NVS storage (`"dim_v1"`), discovery/completion records, Timeline/Postcard hooks, and fixed-buffer JSON serializers are complete in `dimensions/` for **Phase 23** frontend integration.

---

## 1. Implemented Secret Dimensions (`DIM_COUNT = 4`)

| ID | Code | Name (Sealed Until Discovered) | Host Area | Atmosphere | Complex Multi-System Unlock Rule | Collectible |
|---|---|---|---|---|---|---|
| `0` | `DIM-AST` | Astral Clockwork | Starlight Peak (`4`) | `Clockwork` | `Explorer` Path + Bond Resonance `R1+` + `3+` World Secrets | `Chrono Gear` |
| `1` | `DIM-ICE` | Glacier Mirror | Penguin Glacier (`1`) | `Mirror Ice` | `Winter Friend` Silver+ + `1+` Rare World Event + Glacier Secret | `Mirror Shard` |
| `2` | `DIM-NUL` | Nullspace Arcade | Neon DJ Plaza (`3`) | `Nullspace` | (`Champion` Path OR `3` Bosses + Secret Vault) + `Boss Slayer` Silver+ + `1+` Cup | `Null Cartridge` |
| `3` | `DIM-DRM` | Whisper Sanctum | Whisper Woods (`2`) | `Sanctum` | Bond Resonance `R2+` + Story Ch.5 + (`Dreamer`/`Guardian` Path OR `Secret Spotter` Silver+) | `Dream Lantern` |

---

## 2. Proposed Phase 23 REST Endpoints (Not Yet Wired in `web_companion.h`)

1. **`GET /api/dimensions`**
   - Calls `dimensions.formatDimensionsJson(buf, 1024)` (fixed buffer, zero heap).
   - Returns:
     ```json
     {
       "v": 1, "disc": 1, "comp": 1, "tot": 4,
       "eligMask": 7, "discMask": 1, "compMask": 1, "colMask": 1, "pts": 3,
       "dims": [
         {
           "id": 0, "code": "DIM-AST", "n": "Astral Clockwork", "atm": "Clockwork",
           "host": 4, "elig": true, "disc": true, "comp": true, "spc": true,
           "ptM": 7, "vis": 2, "col": "Chrono Gear", "dDay": 20261230, "cDay": 20261230
         }
       ]
     }
     ```
   - Undiscovered dimensions intentionally emit `"n": "???"` and `"col": ""` so secret names and collectibles are never spoiled before discovery.
2. **`GET /api/dimensions/enter?d=0..3`** (Device-First `rejectIfBusy(false)` guarded)
   - Calls `dimensions.enterDimension(d, millis())`; returns `403` / `400` if locked or invalid.
3. **`GET /api/mode?m=dim`** (Device-First `rejectIfBusy(false)` guarded)
   - Opens `STATE_DIMENSIONS` on OLED.
4. **Homepage Placement Rule for Phase 23:**
   - Render inside **Section 6 (`#sec-world`, beneath `#worldEventsPanel`)** preserving exact immutable homepage order `1..6`.
