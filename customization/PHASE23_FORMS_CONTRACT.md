# Phase 17 → Phase 23 Integration Contract
## Alternate Forms & Expanded Accessories (Backend Contract Only)

> **Phase 17 Rule:** Zero WebUI / HTML / CSS / JS / `web_companion.h` changes are made in Phase 17.
> All Alternate Forms, expanded 12-item Accessories inventory, compatibility rules, monochrome renderers, and fixed-buffer JSON serializers are complete in `customization/` for **Phase 23** frontend integration.

---

## 1. Alternate Forms (`FORM_COUNT = 6`)

| ID | Code | Name | Unlock Condition | Visual Identity (Monochrome OLED) |
|---|---|---|---|---|
| `0` | `FRM-STD` | Classic Form | Always unlocked | Standard DeskBuddy |
| `1` | `FRM-GRD` | Aegis Guardian | Bond `Lv3+` & (`Guardian` Path OR `Focus Master` Bronze+) | Corner Aegis shields + protective pulse |
| `2` | `FRM-EXP` | Rift Pathfinder | `3+` World Secrets & (`Explorer` Path OR `1+` Secret Dimension) | Mini compass rose + top scan ticks |
| `3` | `FRM-CHP` | Apex Champion | `1+` Boss + `1+` Cup + (`Champion` Path OR `Boss Slayer` Silver+) | Outer-edge pixel victory wings |
| `4` | `FRM-DRM` | Astral Dreamer | Bond Resonance `R1+` & (`Dreamer` Path OR Story Ch.5) | Crescent moon + drifting dream motes |
| `5` | `FRM-SEC` | Chrono Phantom *(Rare Secret)* | `1+` Secret Dimension + Ascension `R2+` + Resonance `R2+` + `1+` Platinum | Orbiting twin dimensional phase rings |

---

## 2. Expanded Accessories (`ACC_COUNT = 12`)

- **Preserved (`0..5`):** `0` None · `1` Winter Scarf · `2` Winter Beanie · `3` Shades · `4` DJ Phones · `5` Elite Crown
- **Added (`6..11`):**
  - `6` **Wizard Hat** (3+ World Secrets OR Buddy Bot) — star twinkles faster on happy/starry/surprised; rare variant adds twin magic sparks
  - `7` **Angel Halo** (Bond Lv3+) — bobbing halo + glow dots on love/happy; rare variant adds seraph tips
  - `8` **Devil Horns** (1+ Boss cleared) — playful twitch on angry/annoyed/wink; rare variant adds ember tips
  - `9` **Flower Crown** (1+ World Secret OR Winter Friend Bronze+) — center bloom opens on happy/love/shy; rare variant adds drifting petals
  - `10` **Space Helmet** (1+ Secret Dimension OR Elite Bot) — blinking comm antenna + visor arc; rare variant adds corner star glint
  - `11` **Butterfly Wings** (5+ Achievements OR Bond Lv4+) — gentle outer-edge wing flap (auto-yields safely when `Apex Champion` outer wings are active so ornaments never collide!)

---

## 3. Proposed Phase 23 REST Endpoints (Not Yet Wired in `web_companion.h`)

1. **`GET /api/forms`**
   - Calls `custom.formatFormsJson(buf, 768)` (fixed buffer, zero heap):
     `{"v":1,"form":0,"formName":"Classic Form","prev":0,"unlMask":31,"unlCnt":5,"tot":6,"rareVar":false,"sw":2,"acc":6,"accName":"Wizard Hat","accEff":6,"accMask":4095,"accTot":12}`
2. **`GET /api/forms/set?f=0..5`** / **`GET /api/forms/revert`** / **`GET /api/forms/variant?v=0|1`**
   - Device-First `rejectIfBusy(false)` guarded.
3. **Existing `GET /api/custom` & `GET /api/custom/set?acc=0..11`**
   - Automatically supports all `12` accessories (`accMask` expanded cleanly to `uint16_t` `0..4095`).
4. **Homepage Placement Rule for Phase 23:**
   - Render inside **Section 5 (`#sec-studio`, Customization & Identity Studio)** without altering immutable sections `1..6`.
