# Phase 20 → Phase 23 WebUI API Contract: Highlight Replay & Website-First Systems

> **Strict Phase 20 Boundary:** No HTTP endpoints were added to `web_companion.h` and no `webui/*` files were modified in Phase 20. All JSON formatters are implemented, zero-heap, bounded, and verified on-device via Serial CLI (`hl json`, `hl item`). Phase 23 will expose these endpoints cleanly in `web_companion.h` and render replays strictly in the browser using existing WebUI assets.

---

## 1. Website-First Systems (No Dedicated OLED UI on ESP32-C3)
Starting in Phase 20, the following 5 systems are **Website-First** (backend logic, NVS persistence, and JSON formatters run on ESP32-C3; rich visual UI belongs strictly to the Phase 23 WebUI):
1. **Memory Timeline & Digital Postcards** (`timeline/TimelineModule.h`, `"time_v1"`)
2. **Secret Dimensions** (`dimensions/DimensionModule.h`, `"dim_v1"`)
3. **Constellation System** (`constellation/ConstellationModule.h`, `"cst_v1"`)
4. **Living Legacy** (`legacy/LegacyModule.h`, `"leg_v1"`)
5. **Highlight Replay** (`highlights/HighlightModule.h`, `"hl_v1"`)

---

## 2. Highlight Replay Planned HTTP Endpoints (Phase 23)

### `GET /api/highlights?type=-1&off=0&lim=4`
- **Formatter:** `highlights.formatHighlightsJson(buf, 896, typeFilter, offset, limit)`
- **Parameters:**
  - `type`: `-1` (all) or `0..7` (`0=Boss, 1=Tournament, 2=Evolution, 3=Dimension, 4=Achievement, 5=Contract, 6=Constellation, 7=Legacy`)
  - `off`: pagination offset (`0, 4, 8, 12`)
  - `lim`: page size (`1..6`, default `4` — guaranteed `< 896 B` zero truncation!)
- **Response Schema:**
```json
{
  "v": 1, "cnt": 8, "cap": 16, "pin": 6, "rdy": 8, "evict": 0,
  "flt": -1, "match": 8, "off": 0, "lim": 4,
  "items": [
    {
      "id": 8, "t": 7, "tn": "Legacy", "res": 5, "rn": "Milestone",
      "frm": 5, "sc": 834, "prm": 36, "tl": 48, "day": 20261230, "up": 42,
      "vis": 11, "asset": "book", "rpl": "ready", "pin": true
    }
  ]
}
```

### `GET /api/highlights/item?id=<id>`
- **Formatter:** `highlights.formatHighlightItemJson(buf, 384, id)`
- Returns full metadata for a single highlight (`ok`, `id`, `t`/`tn`, `res`/`rn`, `frm`, `sc`, `prm`, `tl` Phase 15 Timeline reference, `day`, `up`, `vis`, `asset`, `rpl`, `pin`, `rare`).

---

## 3. Browser Replay Presentation Rules (Phase 23)
- Render replays exclusively inside the browser (Section 6 `#sec-progress` / Living Legacy & Timeline drawer — preserving the immutable visual-first homepage hierarchy).
- Reconstruct lightweight visual highlight cards/animations purely from existing WebUI character sprites (`frm` 0..5), existing visual icons (`asset`: `spark`, `crown`, `sword`, `globe`, `heart`, `trophy`, `star`, `snow`, `portal`, `ghost`, `flame`, `book`), and linked Phase 15 Memory Timeline entries (`tl` -> `timelineSeq`).
- Zero video streams, zero ESP32 frame buffers, zero OLED replay commands.
