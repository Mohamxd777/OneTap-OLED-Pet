/* ===== PHASE 23 FRONTEND INTEGRATION: PHASES 15-22 & CREATIVE STUDIO ===== */
(() => {
const $ = id => document.getElementById(id);
const esc = s => String(s ?? '').replace(/[&<>"']/g, m => ({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));
const note = (msg, err) => {
  const t = $('toast'); if (!t) return;
  t.textContent = msg; t.className = 'toast show' + (err ? ' bad' : '');
  clearTimeout(t._p23t); t._p23t = setTimeout(() => t.classList.remove('show'), 2800);
};
async function api(url, method = 'GET', body = null) {
  window.__DB_NET_LOG__ = window.__DB_NET_LOG__ || [];
  window.__DB_NET_LOG__.push({ url, method, t: Date.now() });
  if (window.__DB_NET_LOG__.length > 200) window.__DB_NET_LOG__.shift();
  const runOnce = async () => {
    const retries = (method === 'GET') ? 1 : 0;
    let lastErr = null;
    for (let attempt = 0; attempt <= retries; attempt++) {
      const ctrl = (typeof AbortController !== 'undefined') ? new AbortController() : null;
      const tid = ctrl ? setTimeout(() => ctrl.abort(), 7500) : null;
      const opt = { method };
      if (ctrl) opt.signal = ctrl.signal;
      if (body !== null) { opt.headers = { 'Content-Type': 'application/x-www-form-urlencoded' }; opt.body = body; }
      try {
        const r = await fetch(url, opt);
        let data = null;
        try { data = await r.json(); } catch { data = { ok: r.ok, err: 'http_' + r.status }; }
        return { status: r.status, ok: r.ok, data };
      } catch (e) {
        lastErr = e;
        if (attempt < retries) await new Promise(res => setTimeout(res, 260));
      } finally {
        if (tid) clearTimeout(tid);
      }
    }
    return { status: 0, ok: false, data: { ok: false, err: String(lastErr && lastErr.message || lastErr) } };
  };
  return window.DB_ENQUEUE_REQ ? window.DB_ENQUEUE_REQ(runOnce, method !== 'GET') : runOnce();
}

const ST = {
  tlFilter: 0, tlItems: [], postcards: [],
  dims: null, forms: null, contracts: null,
  constNodes: [], constMeta: null, constSel: 0,
  hlData: null, hlAnimId: 0,
  recStatus: null, recDiag: null, recPending: null,
  cTab: 'pixel',
  pxStatus: null, pxImg: null, pxCrop: { x: 0, y: 0, w: 128, h: 64 }, pxDrag: null,
  pxCfg: { thr: 128, brt: 0, dither: true, inv: false, prof: 0, slot: 0, name: 'MyArt' },
  pxBitmap: new Uint8Array(1024), pxCrc: 0, pxXferActive: false, pxXferId: 0,
  musStatus: null, musNotes: [{f:523,b:2,r:1},{f:659,b:2,r:1},{f:784,b:2,r:1},{f:1047,b:4,r:0}],
  mail: null, mailFilter: 'all', mailOpenId: 0,
  cal: null, calEditId: 0,
  card: null,
  pair: null, pairTimerId: 0, pairExpAt: 0, provPollId: 0,
  seq: null, seqSteps: [{k:1,p:0},{k:4,p:0}], seqRunning: -1, seqSlotStatus: {},
  btImg: null, btFrame: 'oled', btBg: 'star', btCap: 'DeskBuddy v2.0', btSticker: true,
  btZoom: 1.0, btPanX: 0, btPanY: 0, btDrag: null
};

const RAR_NAMES = ['Common', 'Rare', 'Epic', 'Legendary'];
const RAR_CLS   = ['', 'cy', 'vio', 'amber'];
const FORM_NAMES = ['Classic Form','Guardian Sentinel','Astral Explorer','Apex Champion','Starlight Dreamer','Chrono Phantom'];
const ACC_NAMES  = ['None','Winter Beanie','Winter Scarf','Earmuffs','Star Halo','Crown','Tiny Headphones','Sunglasses','Hero Cape','Wizard Hat','Flower Crown','Butterfly Wings'];
const MUS_PRESETS = ['Sunrise Chime','Retro Pulse','Starlight Waltz','Desk Fanfare','SFX: Chirp Up','SFX: Coin Spark','SFX: Soft Bell'];
const SEQ_ACTS = [[1,'Desk Profile (0-3)'],[2,'Cute Scene (1-28)'],[3,'Emotion (0-13)'],[4,'OLED Dim (0/1)'],[5,'Auto-Mood (0/1)'],[6,'Melody Preset (0-6)'],[7,'Pixel Slot (0-3)']];

// ===== FNV-1a 32-bit (exact match to PixelWorkshopTypes.h) =====
function fnv1a32(bytes) {
  let h = 2166136261 >>> 0;
  for (let i = 0; i < bytes.length; i++) {
    h ^= bytes[i];
    h = Math.imul(h, 16777619) >>> 0;
  }
  return h >>> 0;
}
function toHex(bytes, start, len) {
  let s = '';
  for (let i = 0; i < len; i++) s += bytes[start + i].toString(16).padStart(2, '0');
  return s;
}

// ===== 1. PHASE 18: ARCADE CONTRACTS TAB HOOK =====
const origArcadeTab = window.setArcadeTab;
window.setArcadeTab = function(t) {
  const cp = $('p23ContractsPanel');
  const ag = $('arcadeGrid');
  if (t === 'contracts') {
    document.querySelectorAll('#arcadeTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.atab === 'contracts'));
    if ($('ghostBanner')) $('ghostBanner').classList.add('hidden');
    if (ag) ag.classList.add('hidden');
    if (cp) { cp.classList.remove('hidden'); P23.loadContracts(); }
    return;
  }
  if (ag) ag.classList.remove('hidden');
  if (cp) cp.classList.add('hidden');
  if (origArcadeTab) origArcadeTab(t);
};

// ===== 2. PHASE 17: ALTERNATE FORMS & 12 ACCESSORIES TAB HOOK =====
const origStudioTab = window.setStudioTab;
window.setStudioTab = function(t) {
  if (t === 'forms') {
    document.querySelectorAll('#studioTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.stab === 'forms'));
    P23.loadForms();
    return;
  }
  if (origStudioTab) origStudioTab(t);
};

// ===== 3. REAL ISO/IEC 18004 QR CODE ENCODER (V1-V4, ECC LEVEL L, BYTE MODE, MASK 0) =====
// Standards-compliant GF(256) Reed-Solomon ECC + zigzag placement + BCH format info (0x77C4).
const QR_GF_EXP = new Uint8Array(512), QR_GF_LOG = new Uint8Array(256);
(() => {
  let x = 1;
  for (let i = 0; i < 255; i++) { QR_GF_EXP[i] = x; QR_GF_LOG[x] = i; x <<= 1; if (x & 256) x ^= 0x11d; }
  for (let i = 255; i < 512; i++) QR_GF_EXP[i] = QR_GF_EXP[i - 255];
})();
function qrGfMul(a, b) { return (a && b) ? QR_GF_EXP[QR_GF_LOG[a] + QR_GF_LOG[b]] : 0; }
function qrRsEcc(data, ecLen) {
  let gen = [1];
  for (let i = 0; i < ecLen; i++) {
    const nxt = new Array(gen.length + 1).fill(0), r = QR_GF_EXP[i];
    for (let j = 0; j < gen.length; j++) { nxt[j] ^= gen[j]; nxt[j + 1] ^= qrGfMul(gen[j], r); }
    gen = nxt;
  }
  const rem = new Uint8Array(ecLen);
  for (let i = 0; i < data.length; i++) {
    const f = data[i] ^ rem[0];
    for (let j = 0; j < ecLen - 1; j++) rem[j] = rem[j + 1] ^ qrGfMul(gen[j + 1], f);
    rem[ecLen - 1] = qrGfMul(gen[ecLen], f);
  }
  return rem;
}
function encodeQrMatrix(text) {
  const bytes = new TextEncoder().encode(text);
  // [version, size, dataCW, ecCW, alignPos]
  const SPECS = [[1,21,19,7,0],[2,25,34,10,18],[3,29,55,15,22],[4,33,80,20,26]];
  const sp = SPECS.find(s => bytes.length <= s[2] - 2);
  if (!sp) return null;
  const [ver, N, dataCW, ecCW, alPos] = sp;
  // Build data bitstream: Byte mode (0100) + 8-bit length + UTF-8 bytes + terminator + pad bytes
  const bits = [0,1,0,0];
  for (let i = 7; i >= 0; i--) bits.push((bytes.length >> i) & 1);
  for (let b of bytes) for (let i = 7; i >= 0; i--) bits.push((b >> i) & 1);
  for (let i = 0; i < 4 && bits.length < dataCW * 8; i++) bits.push(0);
  while (bits.length & 7) bits.push(0);
  const cw = new Uint8Array(dataCW);
  for (let i = 0; i < bits.length / 8; i++) {
    let v = 0; for (let b = 0; b < 8; b++) v = (v << 1) | bits[i * 8 + b]; cw[i] = v;
  }
  for (let i = bits.length / 8, p = 0; i < dataCW; i++, p ^= 1) cw[i] = p ? 0x11 : 0xec;
  const ec = qrRsEcc(cw, ecCW);
  const allBits = [];
  for (let b of cw) for (let i = 7; i >= 0; i--) allBits.push((b >> i) & 1);
  for (let b of ec) for (let i = 7; i >= 0; i--) allBits.push((b >> i) & 1);

  const g = Array.from({ length: N }, () => new Uint8Array(N));
  const r = Array.from({ length: N }, () => new Uint8Array(N));
  const setMod = (row, col, val) => { g[row][col] = val ? 1 : 0; r[row][col] = 1; };
  const finder = (r0, c0) => {
    for (let dr = -1; dr <= 7; dr++) for (let dc = -1; dc <= 7; dc++) {
      const rr = r0 + dr, cc = c0 + dc;
      if (rr < 0 || rr >= N || cc < 0 || cc >= N) continue;
      const inB = dr >= 0 && dr <= 6 && dc >= 0 && dc <= 6;
      const onE = dr === 0 || dr === 6 || dc === 0 || dc === 6;
      const inC = dr >= 2 && dr <= 4 && dc >= 2 && dc <= 4;
      setMod(rr, cc, inB && (onE || inC));
    }
  };
  finder(0, 0); finder(0, N - 7); finder(N - 7, 0);
  if (alPos) {
    for (let dr = -2; dr <= 2; dr++) for (let dc = -2; dc <= 2; dc++) {
      setMod(alPos + dr, alPos + dc, Math.abs(dr) === 2 || Math.abs(dc) === 2 || (!dr && !dc));
    }
  }
  for (let i = 8; i < N - 8; i++) { setMod(6, i, !(i & 1)); setMod(i, 6, !(i & 1)); }
  // Reserve format areas + dark module (4*ver+9, 8)
  for (let i = 0; i < 9; i++) { r[8][i] = 1; r[i][8] = 1; }
  for (let i = 0; i < 8; i++) { r[8][N - 1 - i] = 1; r[N - 1 - i][8] = 1; }
  setMod(4 * ver + 9, 8, 1);

  // Zigzag upward/downward placement with Mask 0: (row + col) % 2 === 0
  let bi = 0, up = true;
  for (let col = N - 1; col > 0; col -= 2) {
    if (col === 6) col--;
    for (let step = 0; step < N; step++) {
      const row = up ? (N - 1 - step) : step;
      for (let dx = 0; dx < 2; dx++) {
        const cc = col - dx;
        if (!r[row][cc]) {
          const bit = bi < allBits.length ? allBits[bi++] : 0;
          g[row][cc] = bit ^ (((row + cc) & 1) === 0 ? 1 : 0);
        }
      }
    }
    up = !up;
  }
  // Place 15-bit BCH Format Info for Level L (01) + Mask 0 (000) = 0x77C4
  const fmt = 0x77C4;
  const fbit = i => (fmt >> i) & 1;
  const c1 = [[8,0],[8,1],[8,2],[8,3],[8,4],[8,5],[8,7],[8,8],[7,8],[5,8],[4,8],[3,8],[2,8],[1,8],[0,8]];
  const c2 = [[N-1,8],[N-2,8],[N-3,8],[N-4,8],[N-5,8],[N-6,8],[N-7,8],[8,N-8],[8,N-7],[8,N-6],[8,N-5],[8,N-4],[8,N-3],[8,N-2],[8,N-1]];
  for (let i = 0; i < 15; i++) {
    const b = fbit(14 - i);
    g[c1[i][0]][c1[i][1]] = b;
    g[c2[i][0]][c2[i][1]] = b;
  }
  return { N, g };
}
function drawQrCanvas(canvas, text, emptyLabel = 'No active pairing token') {
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  ctx.fillStyle = '#ffffff'; ctx.fillRect(0, 0, canvas.width, canvas.height);
  if (!text) {
    ctx.fillStyle = '#1e293b'; ctx.font = '12px monospace'; ctx.textAlign = 'center';
    ctx.fillText(emptyLabel, canvas.width / 2, canvas.height / 2);
    return;
  }
  const qr = encodeQrMatrix(text);
  if (!qr) {
    ctx.fillStyle = '#b91c1c'; ctx.font = '11px monospace'; ctx.textAlign = 'center';
    ctx.fillText('Payload too long for QR', canvas.width / 2, canvas.height / 2);
    return;
  }
  const quiet = 4, scale = Math.max(2, Math.floor(canvas.width / (qr.N + quiet * 2)));
  const total = qr.N * scale, ox = Math.floor((canvas.width - total) / 2);
  ctx.fillStyle = '#000000';
  for (let row = 0; row < qr.N; row++) {
    for (let col = 0; col < qr.N; col++) {
      if (qr.g[row][col]) ctx.fillRect(ox + col * scale, ox + row * scale, scale, scale);
    }
  }
}
window.DB_ENCODE_QR = encodeQrMatrix;

// ===== 4. PIXEL WORKSHOP: 2:1 INTERACTIVE CROP & 128x64 MONOCHROME CONVERTER =====
function clampCrop() {
  if (!ST.pxImg) return;
  const iw = ST.pxImg.width, ih = ST.pxImg.height;
  let w = Math.max(32, Math.min(ST.pxCrop.w, iw));
  let h = w / 2;
  if (h > ih) { h = ih; w = h * 2; }
  let x = Math.max(0, Math.min(ST.pxCrop.x, iw - w));
  let y = Math.max(0, Math.min(ST.pxCrop.y, ih - h));
  ST.pxCrop = { x, y, w, h };
}
function resetCrop() {
  if (!ST.pxImg) return;
  const iw = ST.pxImg.width, ih = ST.pxImg.height;
  const w = (iw / ih >= 2) ? ih * 2 : iw;
  const h = w / 2;
  ST.pxCrop = { x: (iw - w) / 2, y: (ih - h) / 2, w, h };
  renderCropAndConvert();
}
function renderCropAndConvert() {
  const cc = $('p23CropCanvas'), oc = $('p23PxOled');
  if (!cc || !oc) return;
  const ctx = cc.getContext('2d');
  ctx.fillStyle = '#080d18'; ctx.fillRect(0, 0, cc.width, cc.height);
  if (!ST.pxImg) {
    ctx.fillStyle = '#94a3b8'; ctx.font = '12px sans-serif'; ctx.textAlign = 'center';
    ctx.fillText('Upload PNG / JPEG / WebP to crop (2:1)', cc.width / 2, cc.height / 2);
  } else {
    clampCrop();
    const img = ST.pxImg;
    const sc = Math.min(cc.width / img.width, cc.height / img.height);
    const dw = img.width * sc, dh = img.height * sc;
    const dx = (cc.width - dw) / 2, dy = (cc.height - dh) / 2;
    ctx.drawImage(img, dx, dy, dw, dh);
    ctx.fillStyle = 'rgba(4,8,18,0.58)'; ctx.fillRect(dx, dy, dw, dh);
    const rx = dx + ST.pxCrop.x * sc, ry = dy + ST.pxCrop.y * sc;
    const rw = ST.pxCrop.w * sc, rh = ST.pxCrop.h * sc;
    ctx.save(); ctx.beginPath(); ctx.rect(rx, ry, rw, rh); ctx.clip();
    ctx.drawImage(img, dx, dy, dw, dh); ctx.restore();
    ctx.strokeStyle = '#38bdf8'; ctx.lineWidth = 2; ctx.strokeRect(rx, ry, rw, rh);
    ctx.fillStyle = '#4fe3c1'; ctx.fillRect(rx + rw - 10, ry + rh - 10, 10, 10);
    cc._map = { dx, dy, sc };

    // Convert cropped region -> exact 128x64 monochrome bitmap
    const tmp = document.createElement('canvas'); tmp.width = 128; tmp.height = 64;
    const tctx = tmp.getContext('2d');
    tctx.drawImage(img, ST.pxCrop.x, ST.pxCrop.y, ST.pxCrop.w, ST.pxCrop.h, 0, 0, 128, 64);
    const id = tctx.getImageData(0, 0, 128, 64).data;
    const gray = new Float32Array(128 * 64);
    for (let i = 0; i < 128 * 64; i++) {
      const l = 0.299 * id[i * 4] + 0.587 * id[i * 4 + 1] + 0.114 * id[i * 4 + 2] + ST.pxCfg.brt;
      gray[i] = Math.max(0, Math.min(255, l));
    }
    ST.pxBitmap.fill(0);
    for (let y = 0; y < 64; y++) {
      for (let x = 0; x < 128; x++) {
        const idx = y * 128 + x;
        const old = gray[idx];
        let on = old >= ST.pxCfg.thr ? 1 : 0;
        if (ST.pxCfg.dither) {
          const err = old - (on ? 255 : 0);
          if (x + 1 < 128) gray[idx + 1] += err * 7 / 16;
          if (y + 1 < 64) {
            if (x > 0)       gray[idx + 127] += err * 3 / 16;
            gray[idx + 128] += err * 5 / 16;
            if (x + 1 < 128) gray[idx + 129] += err * 1 / 16;
          }
        }
        if (ST.pxCfg.inv) on ^= 1;
        if (on) ST.pxBitmap[y * 16 + (x >> 3)] |= (0x80 >> (x & 7));
      }
    }
    ST.pxCrc = fnv1a32(ST.pxBitmap);
  }

  // Render exact 128x64 pixelated OLED preview (no smoothing!)
  const octx = oc.getContext('2d');
  octx.imageSmoothingEnabled = false;
  octx.fillStyle = '#030812'; octx.fillRect(0, 0, 128, 64);
  octx.fillStyle = '#38e8ff'; // SSD1306 hardware blue tint (data itself is 1-bit monochrome!)
  for (let y = 0; y < 64; y++) {
    for (let x = 0; x < 128; x++) {
      if (ST.pxBitmap[y * 16 + (x >> 3)] & (0x80 >> (x & 7))) octx.fillRect(x, y, 1, 1);
    }
  }
  const meta = $('p23PxMeta');
  if (meta) meta.textContent = `128x64 | 1,024 B (8x128 B chunks) | Profile: ssd1306_128x64_mono1 | CRC: ${ST.pxCrc.toString(16).padStart(8,'0')}`;
}
function bindCropCanvas() {
  const cc = $('p23CropCanvas'); if (!cc || cc._bound) return; cc._bound = true;
  const pt = e => {
    const r = cc.getBoundingClientRect();
    return { x: (e.clientX - r.left) * (cc.width / r.width), y: (e.clientY - r.top) * (cc.height / r.height) };
  };
  cc.addEventListener('pointerdown', e => {
    if (!ST.pxImg || !cc._map) return;
    cc.setPointerCapture(e.pointerId);
    const p = pt(e), m = cc._map;
    const rx = m.dx + ST.pxCrop.x * m.sc, ry = m.dy + ST.pxCrop.y * m.sc;
    const rw = ST.pxCrop.w * m.sc, rh = ST.pxCrop.h * m.sc;
    const onCorner = (Math.abs(p.x - (rx + rw)) < 18 && Math.abs(p.y - (ry + rh)) < 18);
    ST.pxDrag = { mode: onCorner ? 'resize' : 'move', sx: p.x, sy: p.y, orig: { ...ST.pxCrop } };
  });
  cc.addEventListener('pointermove', e => {
    if (!ST.pxDrag || !cc._map) return;
    const p = pt(e), sc = cc._map.sc;
    const dx = (p.x - ST.pxDrag.sx) / sc, dy = (p.y - ST.pxDrag.sy) / sc;
    if (ST.pxDrag.mode === 'move') {
      ST.pxCrop.x = ST.pxDrag.orig.x + dx;
      ST.pxCrop.y = ST.pxDrag.orig.y + dy;
    } else {
      ST.pxCrop.w = Math.max(32, ST.pxDrag.orig.w + dx);
      ST.pxCrop.h = ST.pxCrop.w / 2;
    }
    renderCropAndConvert();
  });
  cc.addEventListener('pointerup', () => { ST.pxDrag = null; });
}

// Local browser artwork library (localStorage — strictly distinct from 4 ESP32 flash slots!)
function loadLocalLib() { try { return JSON.parse(localStorage.getItem('db_px_lib_v1') || '[]'); } catch { return []; } }
function saveLocalLib(arr) { try { localStorage.setItem('db_px_lib_v1', JSON.stringify(arr.slice(0, 12))); } catch {} }

// ===== 5. MAIN P23 CONTROLLER =====
window.P23 = {
  // --- Phase 18: Arcade Contracts ---
  _contractsTarget: 'p23ContractsPanel',
  async loadContracts(targetId) {
    if (targetId) this._contractsTarget = targetId;
    const box = $(this._contractsTarget || 'p23ContractsPanel'); if (!box) return;
    box.innerHTML = '<div class="sec-sub">Loading Arcade Challenge Contracts...</div>';
    const r = await api('/api/contracts');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Contracts unavailable (offline).</div>'; return; }
    ST.contracts = r.data;
    const d = r.data;
    const stLbl = ['Active', 'Completed', 'Expired'];
    const diffCls = ['mint', 'cy', 'amber'];
    box.innerHTML =
      `<div class="p23-row" style="margin-bottom:8px"><div><strong>Arcade Challenge Contracts</strong> <span class="badge mint">Completed: ${d.done}</span> <span class="badge amber">Master: ${d.mst}</span></div>` +
      `<button class="btn-sm" onclick="P23.refreshContracts()">Refresh Completed Board</button></div>` +
      `<div class="p23-grid3">${(d.slots || []).map(s =>
        `<div class="p23-card ${s.st===1?'lit':(s.st===2?'warn':'')}">` +
        `<div class="p23-row"><b>#${s.id} ${esc(s.gName)}</b><span class="badge ${diffCls[s.diff]||''}">${esc(s.dName)}</span></div>` +
        `<div class="sec-sub" style="margin:0">${esc(s.objName)} &middot; Target: <b>${s.tgt}</b> &middot; Best: <b>${s.best}</b></div>` +
        `<div class="p23-row"><span class="badge">${stLbl[s.st]||'Active'}</span><span class="badge vio">+${s.xp} XP</span></div>` +
        `${s.maxTry>0?`<div class="sec-sub" style="margin:0">Attempts: ${s.tries}/${s.maxTry}</div>`:''}</div>`
      ).join('')}</div>`;
  },
  async refreshContracts() {
    const r = await api('/api/contracts/refresh', 'POST');
    note(r.ok ? 'Contract board refreshed!' : 'Complete or expire at least 1 contract first.', !r.ok);
    this.loadContracts();
  },

  // --- Phase 17: Alternate Forms & 12 Accessories ---
  _formsTarget: 'studioContent',
  async loadForms(targetId) {
    if (targetId) this._formsTarget = targetId;
    const box = $(this._formsTarget || 'studioContent'); if (!box) return;
    box.innerHTML = '<div class="sec-sub">Loading Alternate Forms & 12 Accessories...</div>';
    const [rf, rc] = await Promise.all([api('/api/forms'), api('/api/custom')]);
    if (!rf.ok) { box.innerHTML = '<div class="sec-sub">Alternate Forms unavailable.</div>'; return; }
    ST.forms = rf.data;
    const f = rf.data, c = rc.ok ? rc.data : { acc: 0, accMask: 15 };
    const formsHtml = (f.forms || []).map(x =>
      `<div class="p23-card ${x.act?'lit':''}">` +
      `<div class="p23-row"><b>${esc(x.n)}</b><span class="badge ${x.act?'mint':(x.unl?'cy':'')}">${x.act?'ACTIVE':(x.unl?'UNLOCKED':'LOCKED')}</span></div>` +
      `<div class="sec-sub" style="margin:0">${esc(x.code)} &middot; ${x.unl ? 'Ready to equip' : 'Locked via progression milestones'}</div>` +
      `<div class="actions-row"><button class="btn-sm ${x.act?'btn-mint':'btn-pri'}" ${x.unl?'':'disabled'} onclick="P23.setForm(${x.id})">${x.act?'Active':'Switch Form'}</button></div></div>`
    ).join('');
    const accMask = c.accMask ?? 15;
    const accHtml = ACC_NAMES.map((name, idx) => {
      const unl = idx === 0 || ((accMask & (1 << idx)) !== 0);
      const act = (c.acc === idx);
      const compatWarn = (idx === 11 && f.act === 3); // Butterfly Wings vs Apex Champion!
      return `<button class="btn-sm ${act?'btn-pri':(unl?'':'')}" ${unl?'':'disabled'} onclick="P23.setAcc(${idx})">${esc(name)}${act?' ✓':''}${compatWarn?' (Hidden on Champion)':''}</button>`;
    }).join('');
    box.innerHTML =
      `<div class="p23-row" style="margin-bottom:8px"><div><b>Alternate Forms (${f.unl}/6)</b> <span class="badge vio">Active: ${esc(f.actName)}</span> <span class="badge">Effective Acc: ${esc(f.effAcc)}</span></div>` +
      `<div class="actions-row"><button class="btn-sm" onclick="P23.revertForm()">Revert Form</button>` +
      `<button class="btn-sm ${f.rareVar?'btn-mint':''}" onclick="P23.toggleRareVar(${f.rareVar?0:1})">Rare Acc Variant: ${f.rareVar?'ON':'OFF'}</button></div></div>` +
      `<div class="p23-grid3" style="margin-bottom:10px">${formsHtml}</div>` +
      `<div class="meta-k" style="margin-bottom:6px">Full 12-Accessory Inventory (Preserved 6 + Phase 17 Expansion 6)</div>` +
      `<div class="p23-chips">${accHtml}</div>`;
  },
  async setForm(fid) {
    const r = await api('/api/forms/set', 'POST', 'f=' + fid);
    note(r.ok ? 'Switched to ' + (FORM_NAMES[fid] || 'Form') : 'Form locked or busy (HTTP ' + r.status + ')', !r.ok);
    this.loadForms();
  },
  async revertForm() { const r = await api('/api/forms/set', 'POST', 'revert=1'); note(r.ok ? 'Reverted form' : 'Revert failed', !r.ok); this.loadForms(); },
  async toggleRareVar(v) { const r = await api('/api/forms/set', 'POST', 'var=' + v); note(r.ok ? 'Updated rare accessory variant' : 'Failed', !r.ok); this.loadForms(); },
  async setAcc(aid) { const r = await api('/api/custom/set?acc=' + aid, 'GET'); note(r.ok ? 'Accessory updated: ' + ACC_NAMES[aid] : 'Accessory locked', !r.ok); this.loadForms(); },

  // --- Phase 16: Secret Dimensions ---
  async loadDimensions() {
    const g = $('p23DimGrid'); if (!g) return;
    const r = await api('/api/dimensions');
    if (!r.ok) { g.innerHTML = '<div class="sec-sub">Secret Dimensions unavailable.</div>'; return; }
    ST.dims = r.data;
    const d = r.data;
    if ($('p23DimBadge')) $('p23DimBadge').textContent = `${d.disc}/${d.tot} Discovered · ${d.comp}/${d.tot} Complete`;
    g.innerHTML = (d.dims || []).map(x => {
      const state = x.comp ? 'COMPLETED' : (x.disc ? 'DISCOVERED' : (x.elig ? 'AVAILABLE' : 'LOCKED'));
      const cls   = x.comp ? 'mint' : (x.disc ? 'cy' : (x.elig ? 'amber' : ''));
      const pts   = [0,1,2].map(p => `<button class="btn-sm ${(x.ptM&(1<<p))?'btn-mint':''}" ${x.disc?'':'disabled'} onclick="P23.dimAct('point',${x.id},${p})">Pt ${p+1}${(x.ptM&(1<<p))?' ✓':''}</button>`).join('');
      return `<div class="p23-card ${x.disc?'lit':(x.elig?'warn':'')}">` +
        `<div class="p23-row"><b>${esc(x.code)} · ${esc(x.n)}</b><span class="badge ${cls}">${state}</span></div>` +
        `<div class="sec-sub" style="margin:0">Atmosphere: ${esc(x.atm)} &middot; ${x.disc ? ('Visits: ' + x.vis) : (x.elig ? 'Rift resonance ready — enter to discover!' : 'Locked — explore World, Bond & Arcade milestones to sense this rift.')}</div>` +
        `${x.col ? `<div class="badge amber">Collectible: ${esc(x.col)}</div>` : ''}` +
        `<div class="actions-row">${!x.disc ? `<button class="btn-pri btn-sm" ${x.elig?'':'disabled'} onclick="P23.dimAct('enter',${x.id},0)">Enter Rift</button>` : pts + `<button class="btn-sm ${x.spc?'btn-mint':'btn-pri'}" onclick="P23.dimAct('special',${x.id},0)">Special${x.spc?' ✓':''}</button>`}</div></div>`;
    }).join('');
  },
  async dimAct(op, id, pt) {
    const r = await api('/api/dimensions/act', 'POST', `op=${op}&id=${id}&pt=${pt}`);
    note(r.ok ? 'Secret Dimension updated!' : 'Dimension locked or already completed', !r.ok);
    this.loadDimensions();
  },

  // --- Phase 19: Interactive Constellation Map ---
  async loadConstellation() {
    const [r0, r1] = await Promise.all([api('/api/constellation?off=0&lim=6'), api('/api/constellation?off=6&lim=6')]);
    if (!r0.ok || !r1.ok) { if ($('p23ConstDetail')) $('p23ConstDetail').textContent = 'Constellation data unavailable.'; return; }
    ST.constMeta = r0.data;
    ST.constNodes = [...(r0.data.nodes || []), ...(r1.data.nodes || [])];
    if ($('p23ConstBadge')) $('p23ConstBadge').textContent = `${r0.data.unl}/${r0.data.tot} Stars · Build A:${r0.data.chA} S:${r0.data.chS}`;
    this.renderConstellation();
  },
  renderConstellation() {
    const wrap = $('p23ConstSvgWrap'), list = $('p23ConstList');
    if (!wrap || !ST.constNodes.length) return;
    const m = ST.constMeta || {};
    const nodes = ST.constNodes;
    let lines = '', circles = '';
    nodes.forEach(n => {
      [n.pA, n.pB].forEach(pid => {
        if (pid >= 0 && nodes[pid]) {
          const p = nodes[pid];
          const lit = n.unl && p.unl;
          lines += `<line x1="${p.x}" y1="${p.y}" x2="${n.x}" y2="${n.y}" stroke="${lit?'#4fe3c1':'rgba(148,163,184,0.3)'}" stroke-width="${lit?1.4:0.8}" stroke-dasharray="${lit?'':'2 2'}"/>`;
        }
      });
    });
    nodes.forEach(n => {
      const isAct = (n.id===5&&m.chA===1)||(n.id===6&&m.chA===2)||(n.id===7&&m.chS===1)||(n.id===8&&m.chS===2);
      const isSel = (n.id === ST.constSel);
      const fill = isAct ? '#fbbf24' : (n.unl ? '#38bdf8' : '#334155');
      circles += `<g style="cursor:pointer" onclick="P23.selectStar(${n.id})">` +
        (isSel ? `<circle cx="${n.x}" cy="${n.y}" r="5.5" fill="none" stroke="#fff" stroke-width="0.9"/>` : '') +
        `<circle cx="${n.x}" cy="${n.y}" r="${n.id===11?3.8:2.8}" fill="${fill}"/>` +
        `<text x="${n.x}" y="${n.y+7.2}" fill="#cbd5e1" font-size="3.3" text-anchor="middle">${n.id+1}</text></g>`;
    });
    wrap.innerHTML = `<svg class="p23-const-svg" viewBox="0 4 128 44" role="img" aria-label="12-Star Constellation Graph">${lines}${circles}</svg>`;
    if (list) {
      list.innerHTML = nodes.map(n => `<button class="btn-sm ${n.id===ST.constSel?'btn-pri':(n.unl?'btn-mint':'')}" onclick="P23.selectStar(${n.id})">${n.id+1}. ${esc(n.n)}</button>`).join('');
    }
    this.selectStar(ST.constSel);
  },
  selectStar(id) {
    ST.constSel = id;
    const n = ST.constNodes[id], m = ST.constMeta || {}, det = $('p23ConstDetail');
    if (!n || !det) return;
    const pre = [n.pA, n.pB].filter(x => x >= 0).map(x => ST.constNodes[x]?.n || ('#' + x)).join(' + ') || 'Origin Star';
    let brBtn = '';
    if (n.grp === 1 && n.unl) brBtn = `<button class="btn-pri btn-sm" onclick="P23.selectBranch(0,${n.id===5?1:2})">Activate Action Focus</button>`;
    if (n.grp === 2 && n.unl) brBtn = `<button class="btn-pri btn-sm" onclick="P23.selectBranch(1,${n.id===7?1:2})">Activate Spirit Focus</button>`;
    det.innerHTML = `<div class="p23-row"><b>${esc(n.code)} · ${esc(n.n)}</b><span class="badge ${n.unl?'mint':''}">${n.unl?'UNLOCKED':'LOCKED'}</span></div>` +
      `<div class="sec-sub" style="margin:4px 0">Prerequisites: ${esc(pre)} &middot; One-Time Milestone: +${n.xp} XP${n.day?(' &middot; Lit: '+n.day):''}</div>` +
      `<div class="actions-row">${brBtn}<span class="sec-sub" style="margin:0">Active Build: Action=${m.chA||0} · Spirit=${m.chS||0} · Resets=${m.rst||0}</span></div>`;
  },
  async selectBranch(p, v) {
    const r = await api('/api/constellation/branch', 'POST', `p=${p}&v=${v}`);
    note(r.ok ? 'Constellation build focus updated!' : 'Unlock star first', !r.ok);
    this.loadConstellation();
  },
  async resetConstellation() {
    const r = await api('/api/constellation/reset', 'POST');
    note(r.ok ? 'Build choices reset (permanent stars preserved!)' : 'Cooldown active (60s) or no choices set', !r.ok);
    this.loadConstellation();
  },

  // --- Phase 15: Memory Timeline & Digital Postcards ---
  async setTlFilter(f) {
    ST.tlFilter = f;
    document.querySelectorAll('#p23TlTabs .tab').forEach(b => b.classList.toggle('act', String(b.dataset.tflt) === String(f)));
    if (f === 'cards') {
      if (!ST.postcards || !ST.postcards.length) {
        const rp0 = await api('/api/postcards?off=0&lim=6');
        const rp1 = await api('/api/postcards?off=6&lim=6');
        ST.postcards = [...(rp0.ok ? rp0.data.cards || [] : []), ...(rp1.ok ? rp1.data.cards || [] : [])];
        if (rp0.ok && $('p23PcBadge')) $('p23PcBadge').textContent = `${rp0.data.unl ?? rp0.data.got ?? 0}/${rp0.data.tot} Postcards`;
      }
      this.renderTimelineLocal();
    } else {
      await this.loadTimeline();
    }
  },
  async loadTimeline() {
    const body = $('p23TlBody'); if (!body) return;
    const flt = (typeof ST.tlFilter === 'number') ? ST.tlFilter : 0;
    const rt  = await api(`/api/timeline?flt=${flt}&off=0&lim=8`);
    const rp0 = await api('/api/postcards?off=0&lim=6');
    const rp1 = await api('/api/postcards?off=6&lim=6');
    if (!rt.ok) { body.innerHTML = '<div class="sec-sub">Memory Timeline unavailable.</div>'; return; }
    ST.tlItems = rt.data.items || [];
    ST.postcards = [...(rp0.ok ? (rp0.data.cards || []) : []), ...(rp1.ok ? (rp1.data.cards || []) : [])];
    if ($('p23TlBadge')) $('p23TlBadge').textContent = `${rt.data.cnt}/${rt.data.cap} Memories (${rt.data.perm} Permanent)`;
    if ($('p23PcBadge') && rp0.ok) $('p23PcBadge').textContent = `${rp0.data.unl}/${rp0.data.tot} Postcards`;
    this.renderTimelineLocal();
  },
  renderTimelineLocal() {
    const body = $('p23TlBody'); if (!body) return;
    const q = ($('p23TlSearch')?.value || '').trim().toLowerCase();
    if (ST.tlFilter === 'cards') {
      const cards = ST.postcards.filter(c => !q || c.t.toLowerCase().includes(q) || c.code.toLowerCase().includes(q));
      body.innerHTML = cards.length ? `<div class="p23-grid3">${cards.map(c =>
        `<div class="p23-card ${c.unl?'lit':''}"><div class="p23-row"><b>${esc(c.code)} · ${esc(c.t)}</b><span class="badge ${RAR_CLS[c.rar]||''}">${RAR_NAMES[c.rar]||''}</span></div>` +
        `<div class="sec-sub" style="margin:0">Stamp: ${esc(c.stmp)} &middot; Theme: ${esc(c.thm)} &middot; ${c.unl ? ('Earned ' + (c.day || 'on device')) : 'Locked'}</div></div>`
      ).join('')}</div>` : '<div class="sec-sub">No matching postcards.</div>';
      return;
    }
    const items = ST.tlItems.filter(m => !q || m.t.toLowerCase().includes(q));
    body.innerHTML = items.length ? items.map(m =>
      `<div class="p23-card ${m.perm?'lit':''}"><div class="p23-row"><b>#${m.seq} ${esc(m.t)}</b>` +
      `<div class="p23-chips">${m.perm?'<span class="badge mint">PERMANENT</span>':''}<span class="badge ${RAR_CLS[m.rar]||''}">${RAR_NAMES[m.rar]||''}</span><span class="badge">${m.day||'Offline'}</span></div></div></div>`
    ).join('') : '<div class="sec-sub">No recorded memories match this filter yet.</div>';
  },

  // --- Phase 20: Living Legacy Summary & Highlight Replay ---
  async refreshLegacySummary() {
    const box = $('p23LegacySummary'); if (!box) return;
    const rl = await api('/api/legacy');
    const rw = await api('/api/world');
    if (!rl.ok) return;
    const l = rl.data, w = rw.ok ? rw.data : {};
    box.innerHTML = [
      `Events Happened: ${l.qInt||0} Quality Interactions`,
      `Permanent Discoveries: ${w.sec||0}/5 World Secrets`,
      `Collected Exhibits: ${l.exh||0}/18 Museum`,
      `World-State Changes: ${l.story||0}/5 Chapters · Resonance ${l.resName||'Tier 0'}`
    ].map(x => `<span class="badge">${esc(x)}</span>`).join('');
  },
  async loadHighlights() {
    const list = $('p23HlList'); if (!list) return;
    const tf = $('p23HlFilter')?.value ?? '-1';
    const r = await api(`/api/highlights?t=${tf}&off=0&lim=4`);
    if (!r.ok) { list.innerHTML = '<div class="sec-sub">Highlights unavailable.</div>'; return; }
    ST.hlData = r.data;
    if ($('p23HlBadge')) $('p23HlBadge').textContent = `${r.data.cnt}/${r.data.cap} Highlights (${r.data.rdy} Ready)`;
    const items = r.data.items || [];
    list.innerHTML = items.length ? items.map(h =>
      `<div class="p23-card ${h.pin?'lit':''}"><div class="p23-row"><b>#${h.id} ${esc(h.tn)} · ${esc(h.rn)}</b><span class="badge cy">${esc(h.asset)}</span></div>` +
      `<div class="sec-sub" style="margin:0">Form: ${esc(FORM_NAMES[h.frm]||'Classic')} &middot; Score: ${h.sc} &middot; ${h.day||'Offline'}${h.tl?(' &middot; Timeline #'+h.tl):''}</div>` +
      `<div class="p23-row"><span class="badge mint">${esc(h.rpl)}</span><button class="btn-pri btn-sm" onclick="P23.playHighlight(${h.id})">Replay in Browser</button></div></div>`
    ).join('') : '<div class="sec-sub">No highlights captured for this category yet.</div>';
  },
  async playHighlight(id) {
    const r = await api('/api/highlights/item?id=' + id);
    if (!r.ok || !r.data.ok) { note('Highlight metadata not found on device', true); return; }
    const h = r.data, cv = $('p23HlCanvas'); if (!cv) return;
    const ctx = cv.getContext('2d'), hero = $('heroCanvas');
    if ($('p23HlStageCap')) $('p23HlStageCap').textContent = `Replaying #${h.id}: ${h.tn} (${h.rn}) · ${FORM_NAMES[h.frm]||'Form'} · Score ${h.sc} · Asset: ${h.asset}`;
    cancelAnimationFrame(ST.hlAnimId);
    const t0 = performance.now();
    const step = now => {
      const p = Math.min(1, (now - t0) / 3200);
      ctx.fillStyle = '#050b16'; ctx.fillRect(0, 0, cv.width, cv.height);
      const grad = ctx.createRadialGradient(128, 64, 8, 128, 64, 110);
      grad.addColorStop(0, h.rare ? 'rgba(251,191,36,0.32)' : 'rgba(56,189,248,0.28)');
      grad.addColorStop(1, 'rgba(5,11,22,0)');
      ctx.fillStyle = grad; ctx.fillRect(0, 0, cv.width, cv.height);
      if (hero) {
        ctx.imageSmoothingEnabled = false;
        const bob = Math.sin(p * Math.PI * 6) * 4;
        ctx.drawImage(hero, 44, 18 + bob, 168, 84);
      }
      ctx.fillStyle = '#4fe3c1'; ctx.font = 'bold 12px monospace'; ctx.textAlign = 'center';
      ctx.fillText(`${h.tn.toUpperCase()} · ${h.rn.toUpperCase()}`, 128, 16);
      ctx.fillStyle = '#fbbf24'; ctx.font = '11px monospace';
      ctx.fillText(`SCORE ${h.sc}  |  ${FORM_NAMES[h.frm]||'Classic'}  |  ${h.asset}`, 128, 118);
      if (p < 1) ST.hlAnimId = requestAnimationFrame(step);
      else ST.hlAnimId = 0;
    };
    ST.hlAnimId = requestAnimationFrame(step);
  },
  stopHighlightAnim() {
    if (ST.hlAnimId) { cancelAnimationFrame(ST.hlAnimId); ST.hlAnimId = 0; }
  },

  // --- Phase 21: Recovery & Safe Mode ---
  async loadRecovery(runChecks = false) {
    const rs = await api('/api/recovery/status');
    const rd = await api('/api/recovery/diagnostics' + (runChecks ? '?run=1' : ''));
    if (!rs.ok || !rd.ok) return;
    ST.recStatus = rs.data; ST.recDiag = rd.data;
    if ($('p23RecModeBadge')) {
      $('p23RecModeBadge').textContent = rs.data.safe ? ('SAFE MODE: ' + rs.data.reason) : 'NORMAL MODE';
      $('p23RecModeBadge').className = 'badge ' + (rs.data.safe ? 'amber' : 'mint');
    }
    if ($('p23RecIsoBadge')) $('p23RecIsoBadge').textContent = 'ISO 0x' + (rs.data.iso || 0).toString(16).padStart(2, '0');
    const box = $('p23RecChecks');
    if (box) {
      box.innerHTML = (rd.data.checks || []).map(c =>
        `<div class="stat-tile"><div class="stat-n p23-st-${esc(c.st)}">${esc(c.st)}</div><div class="stat-l">${esc(c.k)}: ${esc(c.d)}</div></div>`
      ).join('');
    }
  },
  runRecoveryCheck() { this.loadRecovery(true); note('Non-destructive recovery checks refreshed'); },
  async stageRecovery(op) {
    const r = await api('/api/recovery/stage', 'POST', 'op=' + op);
    const bar = $('p23RecConfirmBar');
    if (!r.ok || !r.data.ok) { note('Failed to stage recovery operation', true); return; }
    ST.recPending = r.data;
    if (bar) {
      bar.classList.remove('hidden');
      bar.innerHTML = `<div class="p23-row"><b>Confirm Recovery: ${esc(r.data.op)}</b><span class="badge amber">Token: ${r.data.token} (${r.data.ttlSec}s)</span></div>` +
        `<div class="sec-sub" style="margin:4px 0">Safe Config Restore resets settings ONLY and preserves ALL progression.</div>` +
        `<div class="actions-row"><button class="btn-coral btn-sm" onclick="P23.confirmRecovery(${r.data.token})">Confirm &amp; Execute (${r.data.token})</button>` +
        `<button class="btn-sm" onclick="P23.cancelRecovery()">Cancel</button></div>`;
    }
  },
  async confirmRecovery(tok) {
    const r = await api('/api/recovery/confirm', 'POST', 'tok=' + tok);
    if ($('p23RecConfirmBar')) $('p23RecConfirmBar').classList.add('hidden');
    note(r.ok ? 'Recovery operation executed!' : 'Confirmation rejected or expired', !r.ok);
    this.loadRecovery(true);
  },
  async cancelRecovery() {
    await api('/api/recovery/cancel', 'POST');
    if ($('p23RecConfirmBar')) $('p23RecConfirmBar').classList.add('hidden');
    note('Pending recovery cancelled');
  },

  // --- Phase 22 (Phase 25 Enhanced): Creative Studio & Companion Services Hub ---
  stopPairTimers() {
    if (ST.pairTimerId) { clearInterval(ST.pairTimerId); ST.pairTimerId = 0; }
    if (ST.provPollId)  { clearInterval(ST.provPollId);  ST.provPollId  = 0; }
  },
  setCreativeTab(tab) {
    if (ST.cTab === 'pair' && tab !== 'pair') this.stopPairTimers();
    ST.cTab = tab;
    document.querySelectorAll('#p23StudioTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.cstab === tab));
    this.renderCreativeTab();
  },
  renderCreativeTab() {
    const body = $('p23CreativeBody'); if (!body) return;
    if (ST.cTab === 'pixel') {
      body.innerHTML =
        `<div class="p23-px-split"><div>` +
        `<div class="actions-row" style="margin-bottom:8px">` +
        `<label class="btn-pri btn-sm" for="p23PxFile">Upload Image (PNG/JPG/WebP)</label>` +
        `<input id="p23PxFile" type="file" accept="image/png,image/jpeg,image/webp" style="display:none" onchange="P23.onPxFile(event)">` +
        `<button class="btn-sm" onclick="P23.resetPxCrop()">Reset 2:1 Crop</button>` +
        `<select id="p23PxProf" class="p23-inp" onchange="P23.onPxProf()"><option value="0">SSD1306 128x64 Mono (Active)</option><option value="1" disabled>Future Color Display (Not Available Yet)</option></select></div>` +
        `<canvas id="p23CropCanvas" width="320" height="180"></canvas>` +
        `<div class="sec-sub" style="margin-top:4px">Drag crop box to move, drag green corner to resize (locked 2:1 ratio for 128x64 OLED). Touch &amp; mouse supported.</div></div>` +
        `<div><div class="meta-k">Actual 128x64 Monochrome OLED Preview (Pixelated)</div>` +
        `<canvas id="p23PxOled" width="128" height="64"></canvas>` +
        `<div id="p23PxMeta" class="mono sec-sub" style="margin:4px 0">128x64 | 1,024 B</div>` +
        `<div class="sec-sub" style="margin:0 0 6px">Note: Blue color comes from SSD1306 display hardware; bitmap data is 1-bit monochrome.</div>` +
        `<div class="p23-grid2">` +
        `<label class="p23-ctrl">Threshold: <span id="p23ThrV">${ST.pxCfg.thr}</span><input type="range" min="0" max="255" value="${ST.pxCfg.thr}" oninput="P23.setPxCfg('thr',+this.value)"></label>` +
        `<label class="p23-ctrl">Brightness: <span id="p23BrtV">${ST.pxCfg.brt}</span><input type="range" min="-80" max="80" value="${ST.pxCfg.brt}" oninput="P23.setPxCfg('brt',+this.value)"></label></div>` +
        `<div class="actions-row" style="margin:6px 0">` +
        `<label class="sec-sub"><input type="checkbox" ${ST.pxCfg.dither?'checked':''} onchange="P23.setPxCfg('dither',this.checked)"> Dither</label>` +
        `<label class="sec-sub"><input type="checkbox" ${ST.pxCfg.inv?'checked':''} onchange="P23.setPxCfg('inv',this.checked)"> Invert</label>` +
        `<input id="p23PxName" class="p23-inp" maxlength="15" value="${esc(ST.pxCfg.name)}" placeholder="Name">` +
        `<select id="p23PxSlot" class="p23-inp"><option value="0">Slot 0</option><option value="1">Slot 1</option><option value="2">Slot 2</option><option value="3">Slot 3</option></select></div>` +
        `<div class="actions-row"><button class="btn-pri btn-sm" onclick="P23.uploadPixelToDevice()">Send to DeskBuddy</button>` +
        `<button class="btn-sm" onclick="P23.cancelPixelXfer()">Cancel</button>` +
        `<button class="btn-mint btn-sm" onclick="P23.saveToLocalLib()">Save Browser Library</button>` +
        `<button class="btn-sm" onclick="P23.exportPxBin()">Export .bin</button></div>` +
        `<div id="p23PxProg" class="sec-sub" style="margin-top:6px">Ready to convert &amp; transfer.</div></div></div>` +
        `<div class="p23-grid2" style="margin-top:10px">` +
        `<div class="p23-card"><b>Device Flash Slots (LittleFS, Max 4)</b><div id="p23PxDevSlots" class="p23-list">Loading...</div></div>` +
        `<div class="p23-card"><b>Personal Browser Artwork Library (Local Only)</b><div id="p23PxLocalLib" class="p23-list"></div></div></div>`;
      bindCropCanvas(); renderCropAndConvert(); this.loadPixelStatus(); this.renderLocalLib();
    } else if (ST.cTab === 'booth') {
      body.innerHTML =
        `<div class="p23-hl-layout"><div class="p23-card">` +
        `<b>Photo Booth — Real Photo Framing &amp; Local Export</b>` +
        `<div class="sec-sub" style="margin:0">Upload any photo (JPEG/PNG/WebP), choose a DeskBuddy frame before or after upload, zoom &amp; drag to fit inside the aperture, and export a clean PNG locally (zero large upload to ESP32).</div>` +
        `<div class="actions-row">` +
        `<label class="btn-pri btn-sm" for="p23BtFile">Upload Photo</label>` +
        `<input id="p23BtFile" type="file" accept="image/jpeg,image/png,image/webp" style="display:none" onchange="P23.onBoothFile(event)">` +
        `<label class="btn-sm" for="p23BtCam">Take Photo</label>` +
        `<input id="p23BtCam" type="file" accept="image/*" capture="environment" style="display:none" onchange="P23.onBoothFile(event)">` +
        `<button class="btn-sm" onclick="P23.resetBoothView()">Reset Crop</button>` +
        `<button class="btn-sm" onclick="P23.clearBoothPhoto()">Clear Photo</button></div>` +
        `<div class="p23-grid2">` +
        `<label class="p23-ctrl">Frame Style<select id="p23BtFr" class="p23-inp" onchange="P23.setBoothCfg('btFrame',this.value)"><option value="oled"${ST.btFrame==='oled'?' selected':''}>Classic OLED</option><option value="gold"${ST.btFrame==='gold'?' selected':''}>Celestial Gold</option><option value="polar"${ST.btFrame==='polar'?' selected':''}>Polaroid Card</option><option value="neon"${ST.btFrame==='neon'?' selected':''}>Neon Arcade</option><option value="winter"${ST.btFrame==='winter'?' selected':''}>Penguin Winter</option></select></label>` +
        `<label class="p23-ctrl">Backdrop<select id="p23BtBg" class="p23-inp" onchange="P23.setBoothCfg('btBg',this.value)"><option value="star"${ST.btBg==='star'?' selected':''}>Starfield</option><option value="ice"${ST.btBg==='ice'?' selected':''}>Penguin Glacier</option><option value="neon"${ST.btBg==='neon'?' selected':''}>Neon DJ Plaza</option><option value="cozy"${ST.btBg==='cozy'?' selected':''}>Cozy Desk</option></select></label></div>` +
        `<label class="p23-ctrl">Zoom: <span id="p23BtZoomV">${ST.btZoom.toFixed(2)}x</span><input id="p23BtZoom" type="range" min="1" max="3.5" step="0.05" value="${ST.btZoom}" oninput="P23.setBoothZoom(+this.value)"></label>` +
        `<div class="actions-row"><input id="p23BtCap" class="p23-inp" maxlength="32" value="${esc(ST.btCap)}" oninput="P23.setBoothCfg('btCap',this.value)" placeholder="Caption">` +
        `<label class="sec-sub"><input type="checkbox" ${ST.btSticker?'checked':''} onchange="P23.setBoothCfg('btSticker',this.checked)"> DeskBuddy Badge</label></div>` +
        `<div class="actions-row"><button class="btn-mint btn-sm" onclick="P23.downloadBooth()">Export PNG (800×500)</button>` +
        `<span id="p23BtInfo" class="sec-sub" style="margin:0">${ST.btImg ? ('Photo loaded (' + ST.btImg.width + '×' + ST.btImg.height + ') — drag preview to pan') : 'No photo uploaded yet'}</span></div></div>` +
        `<div class="p23-hl-stage"><canvas id="p23BoothCanvas" width="512" height="320" style="cursor:grab;touch-action:none"></canvas>` +
        `<div class="sec-sub" style="margin-top:4px">Drag photo inside frame to adjust position (mouse &amp; touch).</div></div></div>`;
      this.bindBoothCanvas();
      this.renderBooth();
    } else if (ST.cTab === 'music') {
      body.innerHTML =
        `<div class="sec-sub" style="margin-top:0">Original passive buzzer melody studio on GPIO3 (monophonic square-wave tones; max 24 notes / 12s; yields automatically to gameplay SFX).</div>` +
        `<div class="meta-k" style="margin-bottom:4px">Original Built-In Melodies &amp; SFX</div>` +
        `<div class="p23-chips" style="margin-bottom:8px">${MUS_PRESETS.map((n,i)=>`<button class="btn-sm" onclick="P23.playPreset(${i})">▶ ${esc(n)}</button>`).join('')}<button class="btn-coral btn-sm" onclick="P23.stopMusic()">■ Stop</button></div>` +
        `<div class="p23-card"><div class="p23-row"><b>Custom Note Sequencer (<span id="p23MusCnt">0</span>/24)</b>` +
        `<div class="actions-row"><input id="p23MusName" class="p23-inp" maxlength="15" value="MyTune">` +
        `<input id="p23MusBpm" class="p23-inp" type="number" min="60" max="220" value="132" style="width:68px" onchange="P23.renderMusNotes()"> BPM` +
        `<select id="p23MusSlot" class="p23-inp"><option value="0">Slot 0</option><option value="1">Slot 1</option><option value="2">Slot 2</option><option value="3">Slot 3</option></select></div></div>` +
        `<div class="actions-row">` +
        `<select id="p23AddNote" class="p23-inp"><option value="0">Rest</option><option value="262">C4</option><option value="294">D4</option><option value="330">E4</option><option value="349">F4</option><option value="392">G4</option><option value="440">A4</option><option value="494">B4</option><option value="523" selected>C5</option><option value="587">D5</option><option value="659">E5</option><option value="784">G5</option><option value="880">A5</option><option value="1047">C6</option></select>` +
        `<select id="p23AddBeat" class="p23-inp"><option value="1">1/16</option><option value="2" selected>1/8</option><option value="4">1/4</option><option value="8">1/2</option></select>` +
        `<select id="p23AddRest" class="p23-inp"><option value="0">Gap 0</option><option value="1" selected>Gap 1/16</option><option value="2">Gap 1/8</option></select>` +
        `<button class="btn-sm" onclick="P23.addMusNote()">+ Add Note</button>` +
        `<button class="btn-sm" onclick="P23.clearMusNotes()">Clear</button>` +
        `<button class="btn-pri btn-sm" onclick="P23.saveCustomMusic()">Save to Device</button>` +
        `<button class="btn-mint btn-sm" onclick="P23.playCustomMusic()">▶ Play Slot</button></div>` +
        `<div id="p23MusChips" class="p23-chips" style="margin-top:6px"></div>` +
        `<div id="p23MusDev" class="sec-sub" style="margin-top:6px">Loading Music Studio...</div></div>`;
      this.renderMusNotes(); this.loadMusicStatus();
    } else if (ST.cTab === 'mail') {
      body.innerHTML =
        `<div class="p23-card" style="margin-bottom:8px"><div class="p23-row"><b>Companion Mailbox</b><span id="p23MailUnreadBadge" class="badge amber">0 Unread</span></div>` +
        `<div class="actions-row">` +
        `<input id="p23MailFrom" class="p23-inp" maxlength="15" value="Phone" placeholder="Sender" style="width:110px">` +
        `<input id="p23MailTxt" class="p23-inp" maxlength="63" placeholder="Short local message (max 63 chars)" style="flex:1;min-width:180px">` +
        `<input id="p23MailSch" class="p23-inp" type="number" placeholder="YYYYMMDD (opt)" style="width:125px">` +
        `<button class="btn-pri btn-sm" onclick="P23.sendMail()">Send to DeskBuddy</button></div>` +
        `<div class="sec-sub" style="margin:4px 0 0">Unread = new/waiting &middot; Read = opened/reviewed &middot; Mark as Unread moves it back to Unread without deleting. Local Wi-Fi only (max 8 saved in LittleFS).</div></div>` +
        `<div id="p23MailTabs" class="tabs" style="margin-bottom:8px">` +
        `<button class="tab${ST.mailFilter==='all'?' act':''}" onclick="P23.setMailFilter('all')">All</button>` +
        `<button class="tab${ST.mailFilter==='unread'?' act':''}" onclick="P23.setMailFilter('unread')">Unread</button>` +
        `<button class="tab${ST.mailFilter==='read'?' act':''}" onclick="P23.setMailFilter('read')">Read</button></div>` +
        `<div id="p23MailList" class="p23-list">Loading Mailbox...</div>`;
      this.loadMailbox();
    } else if (ST.cTab === 'cal') {
      body.innerHTML =
        `<div class="p23-card"><div class="p23-row"><b>Mini Calendar &amp; ESP32 Device Reminders</b><span id="p23CalClk" class="badge">Clock?</span></div>` +
        `<div class="sec-sub" style="margin:0 0 6px">Saved events trigger an OLED reminder card + buzzer chime on DeskBuddy once when the synced clock reaches the scheduled date &amp; optional time (respects mute, gameplay &amp; physical controls).</div>` +
        `<div class="actions-row"><input id="p23CalDate" class="p23-inp" type="date" value="2026-12-30">` +
        `<input id="p23CalTime" class="p23-inp" type="time" title="Optional reminder time (leave empty for all-day)">` +
        `<input id="p23CalTitle" class="p23-inp" maxlength="23" placeholder="Event title">` +
        `<input id="p23CalDesc" class="p23-inp" maxlength="39" placeholder="Short note">` +
        `<label class="sec-sub"><input id="p23CalRem" type="checkbox" checked> Alert</label>` +
        `<button id="p23CalSaveBtn" class="btn-pri btn-sm" onclick="P23.saveCalEvent()">Add Event</button>` +
        `<button id="p23CalCancelBtn" class="btn-sm hidden" onclick="P23.cancelCalEdit()">Cancel</button></div>` +
        `<div id="p23CalList" class="p23-list" style="margin-top:8px">Loading Calendar...</div></div>`;
      this.loadCalendar();
    } else if (ST.cTab === 'know') {
      body.innerHTML =
        `<div class="p23-card"><div class="p23-row"><b>Offline Knowledge Cards (24)</b>` +
        `<div class="actions-row"><select id="p23KnowCat" class="p23-inp"><option value="-1">All Categories</option><option value="0">Technology</option><option value="1">Science</option><option value="2">Space</option><option value="3">Engineering</option><option value="4">Nature</option><option value="5">General</option></select>` +
        `<button class="btn-mint btn-sm" onclick="P23.loadKnowledge()">Random Card</button></div></div>` +
        `<div id="p23KnowCard" class="p23-detail">Click Random Card to browse offline knowledge cards.</div></div>`;
      this.loadKnowledge();
    } else if (ST.cTab === 'pair') {
      body.innerHTML =
        `<div class="p23-hl-layout"><div class="p23-card"><b>QR Companion Pairing (Real ISO-18004 QR)</b>` +
        `<div class="sec-sub" style="margin:0">Hardware RNG 8-char single-use token (5-min expiry). <b>NEVER encodes Wi-Fi passwords.</b> Scan with phone camera to open <code>/pair?t=...</code>.</div>` +
        `<div id="p23PairMeta" class="p23-detail">Loading pairing status...</div>` +
        `<div class="actions-row"><button class="btn-pri btn-sm" onclick="P23.genPair()">Generate / Regenerate QR</button>` +
        `<button class="btn-coral btn-sm" onclick="P23.revokePair(false)">Revoke Token</button>` +
        `<button class="btn-sm" onclick="P23.revokePair(true)">Revoke All Sessions</button></div></div>` +
        `<div class="p23-hl-stage"><canvas id="p23QrCanvas" width="212" height="212"></canvas>` +
        `<div id="p23QrUrl" class="mono sec-sub" style="margin-top:4px;word-break:break-all"></div></div></div>` +
        `<div class="p23-hl-layout" style="margin-top:10px"><div class="p23-card">` +
        `<div class="p23-row"><b>First-Time Wi-Fi Provisioning (Validate-Before-Commit)</b><span id="p23ProvBadge" class="badge">IDLE</span></div>` +
        `<div class="sec-sub" style="margin:0">Connect a new 2.4 GHz network safely: DeskBuddy tests credentials in RAM first and only saves to NVS after connecting. Failed attempts never overwrite working saved Wi-Fi.</div>` +
        `<div class="actions-row" style="margin-top:6px"><button class="btn-sm" onclick="P23.toggleSetupAp(true)">Start Setup AP (MiniAgent-Setup)</button>` +
        `<button class="btn-sm" onclick="P23.toggleSetupAp(false)">Stop Setup AP</button></div>` +
        `<div class="actions-row" style="margin-top:6px"><input id="p23ProvSsid" class="p23-inp" maxlength="31" placeholder="2.4 GHz Wi-Fi SSID">` +
        `<input id="p23ProvPass" class="p23-inp" type="password" maxlength="63" placeholder="Password (RAM-only, never logged)">` +
        `<button id="p23ProvBtn" class="btn-pri btn-sm" onclick="P23.submitWifiProv()">Test &amp; Save Wi-Fi</button></div>` +
        `<div id="p23ProvMsg" class="sec-sub" style="margin-top:4px">Setup AP: MiniAgent-Setup @ 192.168.4.1/wifi (no password in QR).</div></div>` +
        `<div class="p23-hl-stage"><canvas id="p23ApQrCanvas" width="180" height="180"></canvas>` +
        `<div class="mono sec-sub" style="margin-top:4px">WIFI:T:nopass;S:MiniAgent-Setup;;</div></div></div>`;
      drawQrCanvas($('p23ApQrCanvas'), 'WIFI:T:nopass;S:MiniAgent-Setup;;');
      this.loadPairing();
    } else if (ST.cTab === 'seq') {
      body.innerHTML =
        `<div class="p23-card" style="margin-bottom:8px"><div class="p23-row"><b>Desk Command Sequence Editor (Whitelisted Safe Actions)</b>` +
        `<div class="actions-row"><input id="p23SeqName" class="p23-inp" maxlength="15" value="FocusStart">` +
        `<select id="p23SeqSlot" class="p23-inp"><option value="0">Slot 0</option><option value="1">Slot 1</option><option value="2">Slot 2</option><option value="3">Slot 3</option></select></div></div>` +
        `<div class="actions-row"><select id="p23SeqAct" class="p23-inp">${SEQ_ACTS.map(a=>`<option value="${a[0]}">${a[1]}</option>`).join('')}</select>` +
        `<input id="p23SeqParam" class="p23-inp" type="number" min="0" max="28" value="0" style="width:70px">` +
        `<button class="btn-sm" onclick="P23.addSeqStep()">+ Step</button>` +
        `<button class="btn-sm" onclick="P23.clearSeqSteps()">Clear</button>` +
        `<button class="btn-pri btn-sm" onclick="P23.saveSeq()">Save Sequence</button></div>` +
        `<div id="p23SeqChips" class="p23-chips" style="margin-top:6px"></div>` +
        `<div id="p23SeqWarn" class="sec-sub" style="margin-top:4px">Respects physical input priority &amp; HTTP 409 Conflict during active games.</div>` +
        `<div id="p23SeqResult" class="sec-sub" style="margin-top:4px"></div></div>` +
        `<div id="p23SeqList" class="p23-grid2">Loading Sequences...</div>`;
      this.renderSeqSteps(); this.loadSequences();
    }
  },

  // --- Pixel Workshop Actions ---
  onPxFile(ev) {
    const f = ev.target.files && ev.target.files[0]; if (!f) return;
    if (!['image/png','image/jpeg','image/webp'].includes(f.type)) { note('Unsupported file type (use PNG/JPEG/WebP)', true); return; }
    if (f.size > 8 * 1024 * 1024) { note('Image too large (max 8 MB)', true); return; }
    const rd = new FileReader();
    rd.onload = () => {
      const img = new Image();
      img.onload = () => { ST.pxImg = img; resetCrop(); note(`Loaded ${img.width}x${img.height} — adjust 2:1 crop!`); };
      img.onerror = () => note('Failed to decode image', true);
      img.src = rd.result;
    };
    rd.readAsDataURL(f);
  },
  resetPxCrop() { resetCrop(); },
  onPxProf() { ST.pxCfg.prof = +($('p23PxProf')?.value || 0); },
  setPxCfg(k, v) {
    ST.pxCfg[k] = v;
    if ($('p23ThrV')) $('p23ThrV').textContent = ST.pxCfg.thr;
    if ($('p23BrtV')) $('p23BrtV').textContent = ST.pxCfg.brt;
    renderCropAndConvert();
  },
  async loadPixelStatus() {
    const box = $('p23PxDevSlots'); if (!box) return;
    const r = await api('/api/pixel/status');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Device Pixel Workshop offline.</div>'; return; }
    ST.pxStatus = r.data;
    box.innerHTML = (r.data.slots || []).map(s =>
      `<div class="p23-row"><span>Slot ${s.s}: <b>${s.ok?esc(s.n):'(empty)'}</b>${s.ok?(' · '+s.crc):''}</span>` +
      `<div class="actions-row">${s.ok?`<button class="btn-pri btn-sm" onclick="P23.pixelAct('show',${s.s})">Show</button><button class="btn-sm" onclick="P23.pixelAct('dismiss',${s.s})">Hide</button><button class="btn-coral btn-sm" onclick="P23.pixelAct('delete',${s.s})">Del</button>`:''}</div></div>`
    ).join('');
  },
  async pixelAct(op, slot) {
    const r = await api('/api/pixel/act', 'POST', `op=${op}&slot=${slot}`);
    note(r.status === 409 ? 'HTTP 409: Physical controls or game active!' : (r.ok ? 'Pixel action complete' : 'Pixel action failed'), !r.ok);
    this.loadPixelStatus();
  },
  async uploadPixelToDevice() {
    if (ST.pxXferActive) { note('Transfer already in progress', true); return; }
    const slot = +($('p23PxSlot')?.value || 0);
    const name = ($('p23PxName')?.value || 'Artwork').trim().slice(0, 15) || 'Artwork';
    ST.pxCfg.name = name; ST.pxCfg.slot = slot;
    ST.pxCrc = fnv1a32(ST.pxBitmap);
    const prog = $('p23PxProg');
    ST.pxXferActive = true;
    try {
      if (prog) prog.textContent = 'Starting transfer...';
      const st = await api('/api/pixel/start', 'POST', `slot=${slot}&prof=0&w=128&h=64&bytes=1024&crc=${ST.pxCrc.toString(16).padStart(8,'0')}&name=${encodeURIComponent(name)}`);
      if (!st.ok || !st.data.ok) throw new Error(st.data.err || ('http_' + st.status));
      ST.pxXferId = st.data.xferId;
      for (let i = 0; i < 8; i++) {
        if (!ST.pxXferActive) throw new Error('cancelled');
        const hex = toHex(ST.pxBitmap, i * 128, 128);
        if (prog) prog.textContent = `Uploading chunk ${i + 1}/8 (${(i + 1) * 128}/1024 B)...`;
        const cr = await api('/api/pixel/chunk', 'POST', `xferId=${ST.pxXferId}&idx=${i}&hex=${hex}`);
        if (!cr.ok || !cr.data.ok) throw new Error(cr.data.err || 'chunk_err');
      }
      const fin = await api('/api/pixel/complete', 'POST', `xferId=${ST.pxXferId}`);
      if (!fin.ok || !fin.data.ok) throw new Error(fin.data.err || 'crc_fail');
      if (prog) prog.textContent = `Device verified CRC ${ST.pxCrc.toString(16).padStart(8,'0')} — saved to Slot ${slot}!`;
      note('Artwork verified & saved to DeskBuddy Flash!');
      this.loadPixelStatus();
    } catch (e) {
      if (prog) prog.textContent = 'Transfer failed: ' + e.message;
      note('Pixel transfer error: ' + e.message, true);
    } finally { ST.pxXferActive = false; }
  },
  async cancelPixelXfer() { ST.pxXferActive = false; await api('/api/pixel/act', 'POST', 'op=cancel'); note('Transfer cancelled'); },
  saveToLocalLib() {
    const lib = loadLocalLib();
    const name = ($('p23PxName')?.value || 'Art').trim().slice(0, 15) || 'Art';
    lib.unshift({ id: Date.now(), name, hex: toHex(ST.pxBitmap, 0, 1024) });
    saveLocalLib(lib); this.renderLocalLib(); note('Saved to browser-local library');
  },
  renderLocalLib() {
    const box = $('p23PxLocalLib'); if (!box) return;
    const lib = loadLocalLib();
    box.innerHTML = lib.length ? lib.map((it, idx) =>
      `<div class="p23-row"><span><b>${esc(it.name)}</b></span><div class="actions-row">` +
      `<button class="btn-sm" onclick="P23.loadFromLib(${idx})">Load</button>` +
      `<button class="btn-sm" onclick="P23.dupLib(${idx})">Dup</button>` +
      `<button class="btn-coral btn-sm" onclick="P23.delLib(${idx})">Del</button></div></div>`
    ).join('') : '<div class="sec-sub">No browser-local designs saved yet.</div>';
  },
  loadFromLib(idx) {
    const it = loadLocalLib()[idx]; if (!it) return;
    for (let i = 0; i < 1024; i++) ST.pxBitmap[i] = parseInt(it.hex.substr(i * 2, 2), 16) || 0;
    ST.pxCrc = fnv1a32(ST.pxBitmap); ST.pxImg = null;
    if ($('p23PxName')) $('p23PxName').value = it.name;
    renderCropAndConvert(); note('Loaded local design: ' + it.name);
  },
  dupLib(idx) { const lib = loadLocalLib(); if (!lib[idx]) return; lib.splice(idx + 1, 0, { ...lib[idx], id: Date.now(), name: (lib[idx].name + '2').slice(0,15) }); saveLocalLib(lib); this.renderLocalLib(); },
  delLib(idx) { const lib = loadLocalLib(); lib.splice(idx, 1); saveLocalLib(lib); this.renderLocalLib(); },
  exportPxBin() {
    const blob = new Blob([ST.pxBitmap], { type: 'application/octet-stream' });
    const a = document.createElement('a'); a.href = URL.createObjectURL(blob); a.download = (ST.pxCfg.name || 'deskbuddy') + '_128x64.bin'; a.click();
  },

  // --- Real Photo Booth (Upload + Zoom/Pan/Crop Clamped to Frame Aperture + Local PNG Export) ---
  _boothAperture(w, h, fr) {
    if (fr === 'polar') return { x: w * 0.11, y: h * 0.10, w: w * 0.78, h: h * 0.67 };
    return { x: w * 0.08, y: h * 0.09, w: w * 0.84, h: h * 0.72 };
  },
  _clampBoothPan(apW, apH) {
    if (!ST.btImg) { ST.btPanX = 0; ST.btPanY = 0; return; }
    const iw = ST.btImg.width, ih = ST.btImg.height;
    const baseScale = Math.max(apW / iw, apH / ih);
    const dw = iw * baseScale * ST.btZoom, dh = ih * baseScale * ST.btZoom;
    const maxX = Math.max(0, (dw - apW) / 2), maxY = Math.max(0, (dh - apH) / 2);
    ST.btPanX = Math.max(-maxX, Math.min(maxX, ST.btPanX));
    ST.btPanY = Math.max(-maxY, Math.min(maxY, ST.btPanY));
  },
  onBoothFile(ev) {
    const f = ev.target.files && ev.target.files[0]; if (!f) return;
    if (f.type && !/^image\/(jpeg|png|webp|gif|bmp)$/.test(f.type)) { note('Unsupported file type (use JPEG/PNG/WebP)', true); return; }
    if (f.size > 12 * 1024 * 1024) { note('Photo too large (max 12 MB)', true); return; }
    const url = URL.createObjectURL(f);
    const img = new Image();
    img.onload = () => {
      URL.revokeObjectURL(url);
      ST.btImg = img; ST.btZoom = 1.0; ST.btPanX = 0; ST.btPanY = 0;
      if ($('p23BtZoom')) $('p23BtZoom').value = '1';
      if ($('p23BtZoomV')) $('p23BtZoomV').textContent = '1.00x';
      if ($('p23BtInfo')) $('p23BtInfo').textContent = `Photo loaded (${img.width}×${img.height}) — drag preview to pan`;
      this.renderBooth();
      note('Photo loaded into Photo Booth!');
    };
    img.onerror = () => { URL.revokeObjectURL(url); note('Failed to decode photo file', true); };
    img.src = url;
  },
  setBoothCfg(k, v) { ST[k] = v; this.renderBooth(); },
  setBoothZoom(z) {
    ST.btZoom = Math.max(1.0, Math.min(3.5, z || 1.0));
    if ($('p23BtZoomV')) $('p23BtZoomV').textContent = ST.btZoom.toFixed(2) + 'x';
    this.renderBooth();
  },
  resetBoothView() {
    ST.btZoom = 1.0; ST.btPanX = 0; ST.btPanY = 0;
    if ($('p23BtZoom')) $('p23BtZoom').value = '1';
    if ($('p23BtZoomV')) $('p23BtZoomV').textContent = '1.00x';
    this.renderBooth();
  },
  clearBoothPhoto() {
    ST.btImg = null; this.resetBoothView();
    if ($('p23BtInfo')) $('p23BtInfo').textContent = 'No photo uploaded yet';
    if ($('p23BtFile')) $('p23BtFile').value = '';
  },
  bindBoothCanvas() {
    const cv = $('p23BoothCanvas'); if (!cv || cv._btBound) return;
    cv._btBound = true;
    const pt = ev => {
      const r = cv.getBoundingClientRect(), t = ev.touches ? ev.touches[0] : ev;
      return { x: (t.clientX - r.left) * (cv.width / r.width), y: (t.clientY - r.top) * (cv.height / r.height) };
    };
    const down = ev => {
      if (!ST.btImg) return;
      ev.preventDefault();
      const p = pt(ev);
      ST.btDrag = { sx: p.x, sy: p.y, ox: ST.btPanX, oy: ST.btPanY };
      cv.style.cursor = 'grabbing';
    };
    const move = ev => {
      if (!ST.btDrag || !ST.btImg) return;
      ev.preventDefault();
      const p = pt(ev);
      ST.btPanX = ST.btDrag.ox + (p.x - ST.btDrag.sx);
      ST.btPanY = ST.btDrag.oy + (p.y - ST.btDrag.sy);
      this.renderBooth();
    };
    const up = () => { ST.btDrag = null; cv.style.cursor = 'grab'; };
    cv.addEventListener('mousedown', down); window.addEventListener('mousemove', move); window.addEventListener('mouseup', up);
    cv.addEventListener('touchstart', down, { passive: false });
    cv.addEventListener('touchmove', move, { passive: false });
    cv.addEventListener('touchend', up);
  },
  _composeBooth(cv) {
    const ctx = cv.getContext('2d'), W = cv.width, H = cv.height, sc = W / 512;
    const bg = ST.btBg || 'star', fr = ST.btFrame || 'oled', cap = ST.btCap || '';
    const g = ctx.createLinearGradient(0, 0, W, H);
    if (bg === 'ice')       { g.addColorStop(0, '#0f2942'); g.addColorStop(1, '#1e3a5f'); }
    else if (bg === 'neon') { g.addColorStop(0, '#2e1065'); g.addColorStop(1, '#0c4a6e'); }
    else if (bg === 'cozy') { g.addColorStop(0, '#292524'); g.addColorStop(1, '#451a03'); }
    else                    { g.addColorStop(0, '#050b16'); g.addColorStop(1, '#0f172a'); }
    ctx.fillStyle = g; ctx.fillRect(0, 0, W, H);

    // Layer 1: Frame outer body
    if (fr === 'polar') {
      ctx.fillStyle = '#f8fafc'; ctx.fillRect(W * 0.07, H * 0.05, W * 0.86, H * 0.90);
    }
    const ap = this._boothAperture(W, H, fr);
    const baseAp = this._boothAperture(512, 320, fr);
    this._clampBoothPan(baseAp.w, baseAp.h);

    // Layer 2: Clipped User Photo strictly inside Frame Aperture
    ctx.save();
    ctx.beginPath(); ctx.rect(ap.x, ap.y, ap.w, ap.h); ctx.clip();
    ctx.fillStyle = '#07101f'; ctx.fillRect(ap.x, ap.y, ap.w, ap.h);
    if (ST.btImg) {
      const iw = ST.btImg.width, ih = ST.btImg.height;
      const fit = Math.max(ap.w / iw, ap.h / ih) * ST.btZoom;
      const dw = iw * fit, dh = ih * fit;
      const dx = ap.x + (ap.w - dw) / 2 + ST.btPanX * sc;
      const dy = ap.y + (ap.h - dh) / 2 + ST.btPanY * sc;
      ctx.imageSmoothingEnabled = true;
      ctx.drawImage(ST.btImg, dx, dy, dw, dh);
    } else {
      ctx.fillStyle = '#64748b'; ctx.font = `600 ${Math.round(14 * sc)}px sans-serif`; ctx.textAlign = 'center';
      ctx.fillText('Upload a photo to place inside this frame', ap.x + ap.w / 2, ap.y + ap.h / 2 - 4 * sc);
      ctx.font = `${Math.round(11 * sc)}px sans-serif`;
      ctx.fillText('Zoom & drag to crop cleanly before exporting PNG', ap.x + ap.w / 2, ap.y + ap.h / 2 + 16 * sc);
    }
    ctx.restore();

    // Layer 3: Frame Border + Decorations OVER the photo!
    const fCol = fr === 'gold' ? '#fbbf24' : (fr === 'neon' ? '#f472b6' : (fr === 'winter' ? '#7dd3fc' : (fr === 'polar' ? '#cbd5e1' : '#38bdf8')));
    ctx.strokeStyle = fCol; ctx.lineWidth = Math.max(2, 4 * sc);
    ctx.strokeRect(ap.x, ap.y, ap.w, ap.h);
    if (fr === 'neon' || fr === 'gold') {
      ctx.strokeStyle = fr === 'gold' ? 'rgba(251,191,36,0.45)' : 'rgba(56,189,248,0.65)';
      ctx.lineWidth = Math.max(1, 2 * sc);
      ctx.strokeRect(ap.x - 6 * sc, ap.y - 6 * sc, ap.w + 12 * sc, ap.h + 12 * sc);
    }
    if (fr === 'winter') {
      ctx.fillStyle = '#e0f2fe';
      [[0.12,0.14],[0.88,0.14],[0.12,0.74],[0.88,0.74],[0.50,0.06]].forEach(([rx, ry]) => {
        ctx.beginPath(); ctx.arc(W * rx, H * ry, 4 * sc, 0, Math.PI * 2); ctx.fill();
      });
    }
    // Optional DeskBuddy character corner badge (renders independently via window.DB_DRAW_FACE!)
    if (ST.btSticker && window.DB_DRAW_FACE) {
      const mini = document.createElement('canvas'); mini.width = 128; mini.height = 64;
      window.DB_DRAW_FACE(mini.getContext('2d'), 1, 0, 0, 0, 0, 0.5, false, 0, 0);
      const bw = 96 * sc, bh = 48 * sc, bx = ap.x + ap.w - bw - 8 * sc, by = ap.y + ap.h - bh - 8 * sc;
      ctx.fillStyle = 'rgba(4,10,16,0.92)'; ctx.fillRect(bx - 2 * sc, by - 2 * sc, bw + 4 * sc, bh + 4 * sc);
      ctx.imageSmoothingEnabled = false;
      ctx.drawImage(mini, bx, by, bw, bh);
      ctx.strokeStyle = fCol; ctx.lineWidth = Math.max(1, 1.5 * sc); ctx.strokeRect(bx - 2 * sc, by - 2 * sc, bw + 4 * sc, bh + 4 * sc);
    }
    // Caption
    ctx.fillStyle = fr === 'polar' ? '#0f172a' : '#e2e8f0';
    ctx.font = `bold ${Math.round(17 * sc)}px sans-serif`; ctx.textAlign = 'center';
    ctx.fillText(cap, W / 2, H * (fr === 'polar' ? 0.89 : 0.92));
  },
  renderBooth() {
    const cv = $('p23BoothCanvas'); if (!cv) return;
    this._composeBooth(cv);
  },
  downloadBooth() {
    const exp = document.createElement('canvas'); exp.width = 800; exp.height = 500;
    this._composeBooth(exp);
    if (exp.toBlob) {
      exp.toBlob(blob => {
        if (!blob) return;
        const url = URL.createObjectURL(blob);
        const a = document.createElement('a'); a.href = url; a.download = 'deskbuddy_photobooth.png';
        document.body.appendChild(a); a.click(); a.remove();
        setTimeout(() => URL.revokeObjectURL(url), 1500);
        note('Exported 800×500 Photo Booth PNG!');
      }, 'image/png');
    } else {
      const a = document.createElement('a'); a.href = exp.toDataURL('image/png'); a.download = 'deskbuddy_photobooth.png'; a.click();
    }
  },

  // --- Music Studio ---
  renderMusNotes() {
    const box = $('p23MusChips'); if (!box) return;
    const bpm = Math.max(60, Math.min(220, +($('p23MusBpm')?.value || 132)));
    let ms = 0;
    ST.musNotes.forEach(n => { ms += ((n.b + n.r) * 15000) / bpm; });
    if ($('p23MusCnt')) $('p23MusCnt').textContent = `${ST.musNotes.length} (${Math.round(ms)}ms)`;
    box.innerHTML = ST.musNotes.map((n, i) =>
      `<span class="p23-note-chip">${n.f?n.f+'Hz':'Rest'} ${n.b}/16 <a href="#" onclick="P23.delMusNote(${i});return false" style="color:#fb7185">×</a></span>`
    ).join('');
  },
  addMusNote() {
    if (ST.musNotes.length >= 24) { note('Max 24 notes reached', true); return; }
    ST.musNotes.push({ f: +$('p23AddNote').value, b: +$('p23AddBeat').value, r: +$('p23AddRest').value });
    this.renderMusNotes();
  },
  delMusNote(i) { ST.musNotes.splice(i, 1); this.renderMusNotes(); },
  clearMusNotes() { ST.musNotes = []; this.renderMusNotes(); },
  async loadMusicStatus() {
    const r = await api('/api/musicstudio/status');
    if (r.ok && $('p23MusDev')) {
      ST.musStatus = r.data;
      $('p23MusDev').textContent = 'Saved Slots: ' + (r.data.custom || []).map(c => `[${c.s}: ${c.u?c.n+' ('+c.cnt+'n)':'empty'}]`).join(' ');
    }
  },
  async playPreset(i) { const r = await api('/api/musicstudio/act', 'POST', `op=play&preset=${i}`); note(r.ok ? 'Playing preset on GPIO3 buzzer' : 'Buzzer busy or muted', !r.ok); },
  async playCustomMusic() { const s = +($('p23MusSlot')?.value || 0); const r = await api('/api/musicstudio/act', 'POST', `op=play&custom=${s}`); note(r.ok ? 'Playing custom slot ' + s : 'Empty slot or buzzer busy', !r.ok); },
  async stopMusic() { await api('/api/musicstudio/act', 'POST', 'op=stop'); note('Stopped buzzer'); },
  async saveCustomMusic() {
    const s = +($('p23MusSlot')?.value || 0), bpm = +($('p23MusBpm')?.value || 132), name = ($('p23MusName')?.value || 'Custom');
    const seq = ST.musNotes.map(n => `${n.f}:${n.b}:${n.r}`).join(',');
    const r = await api('/api/musicstudio/act', 'POST', `op=save&slot=${s}&bpm=${bpm}&name=${encodeURIComponent(name)}&seq=${encodeURIComponent(seq)}`);
    note(r.ok ? 'Saved melody to DeskBuddy Flash!' : 'Invalid melody (check 1-24 notes & <=12s)', !r.ok);
    this.loadMusicStatus();
  },

  // --- Mailbox (All / Unread / Read Filters + Open + Mark Read / Mark Unread + Delete) ---
  setMailFilter(f) {
    ST.mailFilter = f;
    document.querySelectorAll('#p23MailTabs .tab').forEach(b => b.classList.toggle('act', b.textContent.toLowerCase() === f));
    this.renderMailbox();
  },
  async loadMailbox() {
    const box = $('p23MailList'); if (!box) return;
    const r = await api('/api/mailbox?off=0&lim=8');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Mailbox unavailable.</div>'; return; }
    ST.mail = r.data;
    this.renderMailbox();
  },
  renderMailbox() {
    const box = $('p23MailList'); if (!box || !ST.mail) return;
    const all = ST.mail.items || [];
    const unreadCnt = all.filter(m => !m.rd).length;
    if ($('p23MailUnreadBadge')) {
      $('p23MailUnreadBadge').textContent = `${unreadCnt} Unread / ${all.length} Total`;
      $('p23MailUnreadBadge').className = 'badge ' + (unreadCnt > 0 ? 'amber' : 'mint');
    }
    const items = ST.mailFilter === 'unread' ? all.filter(m => !m.rd)
                : (ST.mailFilter === 'read' ? all.filter(m => !!m.rd) : all);
    if (!items.length) {
      const emptyMsg = ST.mailFilter === 'unread' ? 'No unread messages.'
                     : (ST.mailFilter === 'read' ? 'No read messages yet.' : 'Mailbox is empty.');
      box.innerHTML = `<div class="sec-sub">${emptyMsg}</div>`;
      return;
    }
    box.innerHTML = items.map(m => {
      const isOpen = ST.mailOpenId === m.id;
      return `<div class="p23-card ${m.rd?'':'lit'}">` +
        `<div class="p23-row"><b>${esc(m.from)}</b><span class="badge ${m.rd?'mint':'amber'}">${m.rd?'READ':'UNREAD'}</span></div>` +
        `<div style="font-weight:${m.rd?400:600}">${esc(m.txt)}</div>` +
        (isOpen ? `<div class="sec-sub" style="margin:4px 0 0">Message #${m.id} &middot; Received: ${m.day||'Offline'}${m.sch?(' &middot; Sched: '+m.sch):''} &middot; Status: ${m.rd?'Read':'Unread'}</div>` : '') +
        `<div class="actions-row" style="margin-top:6px">` +
        `<button class="btn-sm" onclick="P23.openMail(${m.id},${m.rd?1:0})">${isOpen?'Collapse':'Open'}</button>` +
        (m.rd ? `<button class="btn-sm" onclick="P23.mailAct('unread',${m.id})">Mark as Unread</button>`
              : `<button class="btn-mint btn-sm" onclick="P23.mailAct('read',${m.id})">Mark as Read</button>`) +
        `<button class="btn-coral btn-sm" onclick="P23.mailAct('delete',${m.id})">Delete</button></div></div>`;
    }).join('');
  },
  async openMail(id, alreadyRead) {
    ST.mailOpenId = (ST.mailOpenId === id) ? 0 : id;
    if (!alreadyRead && ST.mailOpenId === id) {
      await this.mailAct('read', id);
    } else {
      this.renderMailbox();
    }
  },
  async sendMail() {
    const from = $('p23MailFrom')?.value || 'Phone', txt = ($('p23MailTxt')?.value || '').trim(), sch = $('p23MailSch')?.value || '0';
    if (!txt || txt.length > 63) { note('Message must be 1..63 characters', true); return; }
    const r = await api('/api/mailbox/act', 'POST', `op=send&from=${encodeURIComponent(from)}&txt=${encodeURIComponent(txt)}&sch=${encodeURIComponent(sch)}`);
    note(r.ok && r.data.ok ? 'Delivered to DeskBuddy Mailbox!' : 'Rejected (duplicate or invalid chars)', !(r.ok && r.data.ok));
    if (r.ok && r.data.ok && $('p23MailTxt')) $('p23MailTxt').value = '';
    this.loadMailbox();
  },
  async mailAct(op, id) {
    const r = await api('/api/mailbox/act', 'POST', `op=${op}&id=${id}`);
    if (!r.ok || !r.data.ok) note('Mailbox action failed', true);
    await this.loadMailbox();
  },

  // --- Mini Calendar (Time Support + Create/Edit/Delete + ESP32 Physical Reminder Status) ---
  async loadCalendar() {
    const box = $('p23CalList'); if (!box) return;
    const r = await api('/api/calendar?off=0&lim=10');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Calendar unavailable.</div>'; return; }
    ST.cal = r.data;
    if ($('p23CalClk')) {
      const hm = (r.data.timeOk && r.data.nowHr !== undefined)
        ? (' ' + String(r.data.nowHr).padStart(2,'0') + ':' + String(r.data.nowMn||0).padStart(2,'0')) : '';
      $('p23CalClk').textContent = r.data.timeOk ? ('Clock Synced: ' + r.data.today + hm) : 'Clock Unsynced (Reminders Paused)';
      $('p23CalClk').className = 'badge ' + (r.data.timeOk ? 'mint' : 'amber');
    }
    const evs = r.data.events || [];
    box.innerHTML = evs.length ? evs.map(e => {
      const tm = (e.hr !== undefined && e.hr <= 23) ? (' ' + String(e.hr).padStart(2,'0') + ':' + String(e.mn||0).padStart(2,'0')) : ' (All-day)';
      const stLbl = e.done ? 'DONE' : (e.notified ? 'NOTIFIED ON DEVICE' : (e.due ? 'REMINDER DUE' : 'UPCOMING'));
      const stCls = e.done ? 'mint' : (e.notified ? 'cy' : (e.due ? 'amber' : ''));
      return `<div class="p23-card ${e.done?'lit':(e.due?'warn':'')}"><div class="p23-row">` +
        `<b>${e.y}-${String(e.m).padStart(2,'0')}-${String(e.d).padStart(2,'0')}${tm} &middot; ${esc(e.t)}</b>` +
        `<span class="badge ${stCls}">${stLbl}</span></div>` +
        `<div class="sec-sub" style="margin:0">${esc(e.ds)}</div>` +
        `<div class="actions-row" style="margin-top:6px">` +
        `<button class="btn-sm" onclick="P23.editCalStart(${e.id})">Edit</button>` +
        `<button class="btn-sm" onclick="P23.calAct('complete',${e.id},${e.done?0:1})">${e.done?'Reopen':'Complete'}</button>` +
        `<button class="btn-coral btn-sm" onclick="P23.calAct('delete',${e.id},0)">Delete</button></div></div>`;
    }).join('') : '<div class="sec-sub">No calendar events yet.</div>';
  },
  editCalStart(id) {
    const ev = (ST.cal && ST.cal.events || []).find(x => x.id === id); if (!ev) return;
    ST.calEditId = id;
    if ($('p23CalDate')) $('p23CalDate').value = `${ev.y}-${String(ev.m).padStart(2,'0')}-${String(ev.d).padStart(2,'0')}`;
    if ($('p23CalTime')) $('p23CalTime').value = (ev.hr !== undefined && ev.hr <= 23) ? `${String(ev.hr).padStart(2,'0')}:${String(ev.mn||0).padStart(2,'0')}` : '';
    if ($('p23CalTitle')) $('p23CalTitle').value = ev.t || '';
    if ($('p23CalDesc'))  $('p23CalDesc').value  = ev.ds || '';
    if ($('p23CalRem'))   $('p23CalRem').checked = !!ev.rem;
    if ($('p23CalSaveBtn'))   $('p23CalSaveBtn').textContent = 'Update Event';
    if ($('p23CalCancelBtn')) $('p23CalCancelBtn').classList.remove('hidden');
  },
  cancelCalEdit() {
    ST.calEditId = 0;
    if ($('p23CalTitle')) $('p23CalTitle').value = '';
    if ($('p23CalDesc'))  $('p23CalDesc').value  = '';
    if ($('p23CalTime'))  $('p23CalTime').value  = '';
    if ($('p23CalSaveBtn'))   $('p23CalSaveBtn').textContent = 'Add Event';
    if ($('p23CalCancelBtn')) $('p23CalCancelBtn').classList.add('hidden');
  },
  async saveCalEvent() {
    const dv = ($('p23CalDate')?.value || '').split('-');
    const tv = ($('p23CalTime')?.value || '').split(':');
    const t = ($('p23CalTitle')?.value || '').trim(), ds = ($('p23CalDesc')?.value || '').trim();
    const rem = $('p23CalRem') ? ($('p23CalRem').checked ? 1 : 0) : 1;
    if (dv.length !== 3 || !t) { note('Enter valid date & title', true); return; }
    const hr = (tv.length === 2 && tv[0] !== '') ? (+tv[0]) : 255;
    const mn = (tv.length === 2 && tv[1] !== '') ? (+tv[1]) : 0;
    const isEdit = ST.calEditId > 0;
    const body = `op=${isEdit?'edit':'add'}${isEdit?('&id='+ST.calEditId):''}&y=${dv[0]}&m=${+dv[1]}&d=${+dv[2]}&hr=${hr}&mn=${mn}&t=${encodeURIComponent(t)}&ds=${encodeURIComponent(ds)}&rem=${rem}`;
    const r = await api('/api/calendar/act', 'POST', body);
    note(r.ok && r.data.ok ? (isEdit ? 'Calendar event updated!' : 'Calendar event saved!') : 'Invalid date/time or full calendar', !(r.ok && r.data.ok));
    if (r.ok && r.data.ok) this.cancelCalEdit();
    this.loadCalendar();
  },
  async calAct(op, id, done) {
    await api('/api/calendar/act', 'POST', `op=${op}&id=${id}&done=${done}`);
    if (op === 'delete' && ST.calEditId === id) this.cancelCalEdit();
    this.loadCalendar();
  },

  async loadKnowledge() {
    const box = $('p23KnowCard'); if (!box) return;
    const cat = $('p23KnowCat')?.value ?? '-1';
    const r = await api('/api/knowledge?cat=' + cat);
    if (!r.ok || !r.data.ok) { box.textContent = 'Knowledge card unavailable.'; return; }
    const c = r.data;
    box.innerHTML = `<div class="p23-row"><b>#${c.id+1} ${esc(c.t)}</b><span class="badge cy">${esc(c.catName)}</span></div><div style="margin-top:6px">${esc(c.f)}</div>`;
  },

  // --- QR Pairing (Real ISO-18004 QR + Live 1s Countdown + First-Time Wi-Fi Provisioning) ---
  _renderPairUi() {
    const d = ST.pair; if (!d) return;
    const left = d.active ? Math.max(0, Math.ceil((ST.pairExpAt - Date.now()) / 1000)) : 0;
    const expired = d.active && left === 0;
    const stateTag = expired ? '<span class="badge coral">EXPIRED</span>'
                   : (d.active ? `<span class="badge mint">ACTIVE (${Math.floor(left/60)}m ${String(left%60).padStart(2,'0')}s left)</span>`
                               : (d.revoked > 0 ? '<span class="badge amber">REVOKED / INACTIVE</span>' : '<span class="badge">INACTIVE</span>'));
    if ($('p23PairMeta')) {
      $('p23PairMeta').innerHTML =
        `Token: ${stateTag} &middot; Active Sessions: <b>${d.sess}/${d.maxSess}</b> &middot; Revoked: ${d.revoked} &middot; <span class="badge mint">Zero Wi-Fi Creds</span>`;
    }
    const qrPayload = (d.active && !expired && d.qr) ? d.qr : '';
    if ($('p23QrUrl')) {
      $('p23QrUrl').innerHTML = qrPayload
        ? `<a href="${esc(qrPayload)}" target="_blank" rel="noopener">${esc(qrPayload)}</a>`
        : (expired ? 'Token expired — click Generate / Regenerate QR.' : 'Click Generate / Regenerate QR to issue a 5-minute single-use local pairing link.');
    }
    drawQrCanvas($('p23QrCanvas'), qrPayload, expired ? 'Token expired — regenerate' : 'No active pairing token');
    if (expired && ST.pairTimerId) { clearInterval(ST.pairTimerId); ST.pairTimerId = 0; }
    // Provisioning status sync
    if ($('p23ProvBadge') && d.provState) {
      $('p23ProvBadge').textContent = d.provState;
      $('p23ProvBadge').className = 'badge ' + (d.provState === 'SUCCESS' ? 'mint' : (d.provState === 'FAILED' ? 'coral' : (d.provState === 'TESTING' ? 'amber' : '')));
    }
    if ($('p23ProvMsg') && d.provState) {
      if (d.provState === 'TESTING') $('p23ProvMsg').textContent = `Testing "${d.provSsid}" in RAM before saving...`;
      else if (d.provState === 'SUCCESS') $('p23ProvMsg').textContent = `Validated & saved "${d.provSsid}" to NVS!`;
      else if (d.provState === 'FAILED') $('p23ProvMsg').textContent = `Failed to connect to "${d.provSsid}" (reason ${d.provReason}). Previous saved Wi-Fi preserved!`;
      else $('p23ProvMsg').textContent = d.apActive ? 'Setup AP ACTIVE: connect phone to "MiniAgent-Setup" (192.168.4.1/wifi).' : 'Setup AP idle — start it anytime for first-time phone setup.';
    }
  },
  async loadPairing() {
    const r = await api('/api/pair/status'); if (!r.ok) return;
    ST.pair = r.data;
    ST.pairExpAt = Date.now() + (r.data.ttlSec || 0) * 1000;
    this._renderPairUi();
    if (ST.pairTimerId) { clearInterval(ST.pairTimerId); ST.pairTimerId = 0; }
    if (r.data.active && (r.data.ttlSec || 0) > 0) {
      ST.pairTimerId = setInterval(() => this._renderPairUi(), 1000);
    }
  },
  async genPair() { const r = await api('/api/pair/act', 'POST', 'op=gen'); note(r.ok ? 'Real scannable 5-min QR token generated!' : 'Failed', !r.ok); this.loadPairing(); },
  async revokePair(all) { await api('/api/pair/act', 'POST', 'op=revoke&all=' + (all ? '1' : '0')); note('Pairing token revoked'); this.loadPairing(); },
  async toggleSetupAp(start) {
    const r = await api('/api/wifi/portal', 'POST', 'op=' + (start ? 'start' : 'stop'));
    note(r.ok ? (start ? 'Setup AP "MiniAgent-Setup" started (192.168.4.1)' : 'Setup AP stopped') : 'Failed to toggle Setup AP', !r.ok);
    this.loadPairing();
  },
  async submitWifiProv() {
    const s = ($('p23ProvSsid')?.value || '').trim(), p = $('p23ProvPass')?.value || '';
    if (!s) { note('Enter a 2.4 GHz Wi-Fi SSID first', true); return; }
    const btn = $('p23ProvBtn'); if (btn) { btn.disabled = true; btn.textContent = 'Testing...'; }
    const r = await api('/api/wifi/provision', 'POST', `ssid=${encodeURIComponent(s)}&pass=${encodeURIComponent(p)}`);
    if ($('p23ProvPass')) $('p23ProvPass').value = ''; // Clear password input immediately!
    if (!r.ok || !r.data.ok) {
      if (btn) { btn.disabled = false; btn.textContent = 'Test & Save Wi-Fi'; }
      note('Provisioning rejected: ' + (r.data.err || 'invalid'), true);
      return;
    }
    note(`Testing "${s}" in RAM before saving...`);
    if (ST.provPollId) clearInterval(ST.provPollId);
    let tries = 0;
    ST.provPollId = setInterval(async () => {
      tries++;
      await this.loadPairing();
      const ps = ST.pair && ST.pair.provState;
      if (ps === 'SUCCESS' || ps === 'FAILED' || tries >= 10) {
        clearInterval(ST.provPollId); ST.provPollId = 0;
        if (btn) { btn.disabled = false; btn.textContent = 'Test & Save Wi-Fi'; }
      }
    }, 1800);
  },

  // --- Desk Command Sequences (Real Execution + Honest Status + Duplicate-Click Lock) ---
  renderSeqSteps() {
    const box = $('p23SeqChips'), w = $('p23SeqWarn'); if (!box) return;
    box.innerHTML = ST.seqSteps.map((s, i) => {
      const lbl = (SEQ_ACTS.find(a => a[0] === s.k) || [0, 'Action'])[1].split(' ')[0];
      return `<span class="p23-note-chip">${esc(lbl)}=${s.p} <a href="#" onclick="P23.delSeqStep(${i});return false" style="color:#fb7185">×</a></span>`;
    }).join('');
    let conflict = '';
    const dims = new Set(ST.seqSteps.filter(s => s.k === 4).map(s => s.p));
    const vis = new Set(ST.seqSteps.filter(s => s.k === 2 || s.k === 3 || s.k === 7).map(s => s.k));
    if (dims.size > 1) conflict = 'Conflict: Contradictory OLED Dim ON/OFF steps!';
    if (vis.size > 1)  conflict = 'Conflict: Scene, Emotion & Pixel Show cannot combine in one sequence!';
    if (w) w.innerHTML = conflict ? `<span style="color:#fb7185">${conflict}</span>` : 'Valid sequence — respects physical input priority & HTTP 409 Conflict.';
  },
  addSeqStep() {
    if (ST.seqSteps.length >= 4) { note('Max 4 steps per sequence', true); return; }
    ST.seqSteps.push({ k: +$('p23SeqAct').value, p: +$('p23SeqParam').value });
    this.renderSeqSteps();
  },
  delSeqStep(i) { ST.seqSteps.splice(i, 1); this.renderSeqSteps(); },
  clearSeqSteps() { ST.seqSteps = []; this.renderSeqSteps(); },
  async loadSequences() {
    const box = $('p23SeqList'); if (!box) return;
    const r = await api('/api/sequences/status');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Command Sequences unavailable.</div>'; return; }
    ST.seq = r.data;
    box.innerHTML = (r.data.slots || []).map(s => {
      const running = ST.seqRunning === s.s;
      const stInfo = ST.seqSlotStatus[s.s] || (s.u ? { label: 'Ready', cls: 'mint' } : { label: 'Empty', cls: '' });
      const bLabel = running ? 'Running...' : stInfo.label;
      const bCls   = running ? 'amber' : stInfo.cls;
      return `<div class="p23-card ${s.u?'lit':''}"><div class="p23-row"><b>Slot ${s.s}: ${s.u?esc(s.n):'(empty)'}</b>` +
        `<div class="p23-chips"><span class="badge">${s.cnt} steps</span><span class="badge ${bCls}">${esc(bLabel)}</span></div></div>` +
        `<div class="actions-row" style="margin-top:6px">${s.u?`<button class="btn-pri btn-sm" ${running?'disabled':''} onclick="P23.runSeq(${s.s})">${running?'Running...':'▶ Execute'}</button><button class="btn-coral btn-sm" ${running?'disabled':''} onclick="P23.delSeq(${s.s})">Delete</button>`:''}</div></div>`;
    }).join('');
  },
  async saveSeq() {
    const slot = +($('p23SeqSlot')?.value || 0), name = ($('p23SeqName')?.value || 'Routine');
    const steps = ST.seqSteps.map(s => `${s.k}:${s.p}`).join(',');
    const r = await api('/api/sequences/act', 'POST', `op=save&slot=${slot}&name=${encodeURIComponent(name)}&steps=${encodeURIComponent(steps)}`);
    if (r.ok && r.data.ok) ST.seqSlotStatus[slot] = { label: 'Saved', cls: 'cy' };
    note(r.ok && r.data.ok ? 'Sequence saved!' : ('Rejected: ' + (r.data.err || 'invalid')), !(r.ok && r.data.ok));
    this.loadSequences();
  },
  async runSeq(s) {
    if (ST.seqRunning >= 0) return; // Duplicate-click protection!
    ST.seqRunning = s;
    this.loadSequences();
    const resEl = $('p23SeqResult');
    if (resEl) resEl.textContent = `Running Slot ${s}...`;
    try {
      const r = await api('/api/sequences/act', 'POST', `op=run&slot=${s}`);
      const d = r.data || {};
      if (r.ok && d.ok) {
        const doneTxt = `Completed (${d.stepsDone ?? '?'}/${d.stepsTot ?? '?'})`;
        ST.seqSlotStatus[s] = { label: doneTxt, cls: 'mint' };
        if (resEl) resEl.textContent = `Slot ${s}: ${doneTxt} on DeskBuddy.`;
        note(`Sequence Slot ${s}: ${doneTxt}!`);
      } else if (r.status === 409) {
        const blkTxt = d.conflictKind === 'blocked_gameplay' ? 'Blocked by gameplay'
                     : (d.status === 'duplicate_blocked' ? 'Duplicate click blocked' : 'Blocked by physical input');
        ST.seqSlotStatus[s] = { label: blkTxt, cls: 'amber' };
        if (resEl) resEl.textContent = `Slot ${s}: ${blkTxt} (${d.err || 'HTTP 409'}).`;
        note(`HTTP 409: ${blkTxt}`, true);
      } else {
        const failTxt = d.status === 'step_failed' ? `Failed at step ${(d.failStep ?? 0) + 1}` : `Failed (${d.err || r.status})`;
        ST.seqSlotStatus[s] = { label: failTxt, cls: 'coral' };
        if (resEl) resEl.textContent = `Slot ${s}: ${failTxt}.`;
        note(`Sequence Slot ${s} ${failTxt}`, true);
      }
    } finally {
      ST.seqRunning = -1;
      await this.loadSequences();
    }
  },
  async delSeq(s) {
    delete ST.seqSlotStatus[s];
    await api('/api/sequences/act', 'POST', `op=delete&slot=${s}`);
    this.loadSequences();
  },

  renderLegacySummaryFrom(d) {
    const el = $('p23LegacySummary');
    if (!el || !d) return;
    el.innerHTML =
      `<span class="badge mint">Bond Lv.${(d.bondLvl??0)+1}</span>` +
      `<span class="badge vio">Resonance R${d.resRank??0}</span>` +
      `<span class="badge amber">Museum ${d.exhCnt??0}/18</span>` +
      `<span class="badge cy">Story ${d.stCnt??0}/5</span>`;
  }
};
// If the user directly loaded/refreshed a Phase 15-22 URL hash, hydrate that single active view now!
if (window.DB_ROUTER && window.DB_ROUTER.page === 'features') {
  window.DB_ROUTER._loadActiveData(false);
}
})();
