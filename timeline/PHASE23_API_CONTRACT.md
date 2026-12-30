# Phase 15 → Phase 23 Integration Contract
## Memory Timeline & Digital Postcards (Backend Contract Only)

> **Phase 15 Rule:** Zero WebUI / HTML / CSS / JS / `web_companion.h` changes are made in Phase 15.
> All firmware structures, fixed-buffer JSON serializers, filters, pagination, and unlock states are implemented and verified in `timeline/` so **Phase 23** can bind directly to them without refactoring firmware logic.

---

## 1. Memory Record Format

Each memory is stored in fixed 16-byte `TimelineMod::MemoryRecord` records inside isolated NVS namespace `"time_v1"` (`TIMELINE_CAPACITY = 32`), with human-readable titles/descriptions resolved from Flash/ROM `MEMORY_CATALOG`:

| JSON Field | C++ Type | Description |
|---|---|---|
| `id` | `uint16_t` | Unique canonical event ID (`1..27` Permanent Milestones; `100..255` Ordinary events) |
| `seq` | `uint32_t` | Strictly increasing monotonic sequence number (guarantees chronological ordering even offline) |
| `cat` | `uint8_t` | Category enum (`0=Evolution, 1=Boss, 2=World, 3=Bond, 4=Arcade, 5=Milestone`) |
| `sys` | `uint8_t` | Origin system (`0=Evolution, 1=Boss, 2=World, 3=Legacy, 4=Progression, 5=Arcade, 6=Custom, 7=Ghost, 8=Focus`) |
| `rar` | `uint8_t` | Rarity (`0=Common, 1=Rare, 2=Epic, 3=Legendary`) |
| `vis` | `uint8_t` | Visual motif ID (`0..11`: Spark, Crown, Sword, Globe, Heart, Trophy, Star, Snow, Portal, Ghost, Flame, Book) |
| `perm` | `bool` | Permanent milestone flag (protected from eviction) |
| `first` | `bool` | First-time milestone flag |
| `day` | `uint32_t` | Reliable local date `YYYYMMDD` (`0` when recorded offline prior to NTP sync) |
| `t` | `const char*` | Compact milestone title (from ROM catalog) |

---

## 2. Digital Postcard Format

12 collectible event souvenir postcards (`POSTCARD_COUNT = 12`, distinct from Museum exhibits & Achievements):

| JSON Field | C++ Type | Description |
|---|---|---|
| `id` | `uint8_t` | Numeric postcard ID (`0..11`) |
| `code` | `const char*` | Unique postal code (`"PC-01"`..`"PC-12"`) |
| `evt` | `uint16_t` | Linked triggering Timeline `eventId` |
| `t` | `const char*` | Postcard title |
| `rar` | `uint8_t` | Rarity (`0..3`) |
| `vis` | `uint8_t` | Visual motif ID (`0..11`) |
| `stmp` | `const char*` | Postal stamp tag (e.g., `"ARENA-01"`, `"EVO-01"`, `"DEV-DIM"`) |
| `thm` | `const char*` | Compact visual theme palette hint (`crimson`, `gold`, `cyan`, `violet`, `celestial`, `matrix`, `emerald`, `frost`, `amber`, `rose`, `aurora`, `neon`) |
| `unl` | `bool` | Unlock state (`true` = collected, `false` = locked) |
| `day` | `uint32_t` | Creation date `YYYYMMDD` (`0` if locked or offline) |

---

## 3. Categories & Filter Operations

| `flt` Param | Enum | Behavior |
|---|---|---|
| `0` | `FILTER_ALL` | All stored memories |
| `1` | `FILTER_FIRST_TIME` | First-time milestones only (`MFLAG_FIRST_TIME`) |
| `2` | `FILTER_RARE` | Rare / Epic / Legendary memories (`rar >= 1`) |
| `3` | `FILTER_PERMANENT` | Permanent protected milestones (`MFLAG_PERMANENT`) |
| `4` | `FILTER_CAT_EVOLUTION` | Evolution & Ascension milestones |
| `5` | `FILTER_CAT_BOSS` | Boss Arena victories |
| `6` | `FILTER_CAT_WORLD` | Living World secrets & events |
| `7` | `FILTER_CAT_BOND` | Bond, Resonance & Story Finale |
| `8` | `FILTER_CAT_ARCADE` | Arcade Wins, Cups, Boss Rush & Ghost Rival |
| `9` | `FILTER_CAT_MILESTONE` | Rare Achievements, Secret Vault, Secret Events, Focus |

---

## 4. Proposed Phase 23 REST Endpoints (Not Yet Wired in `web_companion.h`)

All backend serializers already exist on `TimelineModule` with fixed caller buffers (zero heap allocation):

1. **`GET /api/timeline?flt=0..9&off=0..31&lim=1..12&ord=desc|asc`**
   - Calls `timeline.formatTimelineJson(buf, 1024, filter, offset, limit, newestFirst)`
   - Returns bounded paginated envelope:
     `{"v":1,"cnt":...,"cap":32,"perm":...,"evict":...,"flt":0,"fltName":"All","match":...,"off":0,"lim":8,"items":[...]}`
2. **`GET /api/postcards?off=0..11&lim=1..12`**
   - Calls `timeline.formatPostcardsJson(buf, 896, offset, limit)`
   - Returns bounded paginated envelope:
     `{"unl":...,"tot":12,"mask":...,"off":0,"lim":6,"cards":[...]}`
3. **Optional `GET /api/mode?m=timeline`**
   - Opens `STATE_TIMELINE` on the OLED (Device-First guarded via `rejectIfBusy(false)`).
4. **Homepage Placement Rule for Phase 23:**
   - Integrate inside **Section 6 (`#sec-world` / `#legacyPanel` sibling)** without altering the immutable 6-section homepage order (`1..6`).
