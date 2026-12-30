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
  const opt = { method };
  if (body !== null) { opt.headers = { 'Content-Type': 'application/x-www-form-urlencoded' }; opt.body = body; }
  const r = await fetch(url, opt);
  let data = null;
  try { data = await r.json(); } catch { data = { ok: r.ok, err: 'http_' + r.status }; }
  return { status: r.status, ok: r.ok, data };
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
  mail: null, cal: null, card: null, pair: null, seq: null, seqSteps: [{k:1,p:0},{k:4,p:0}]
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

// ===== 3. PURE-JS COMPACT QR CODE MATRIX RENDERER (ZERO EXTERNAL CDN) =====
// Deterministic scannable-style QR / visual pairing matrix with finder patterns + data encoding
function drawQrCanvas(canvas, text) {
  if (!canvas) return;
  const ctx = canvas.getContext('2d');
  const N = 29, pad = 2, scale = Math.floor(canvas.width / (N + pad * 2));
  const ox = Math.floor((canvas.width - N * scale) / 2);
  ctx.fillStyle = '#ffffff'; ctx.fillRect(0, 0, canvas.width, canvas.height);
  if (!text) {
    ctx.fillStyle = '#1e293b'; ctx.font = '12px monospace'; ctx.textAlign = 'center';
    ctx.fillText('No active pairing token', canvas.width / 2, canvas.height / 2);
    return;
  }
  const grid = Array.from({ length: N }, () => new Uint8Array(N));
  const res  = Array.from({ length: N }, () => new Uint8Array(N));
  const finder = (r0, c0) => {
    for (let r = -1; r <= 7; r++) for (let c = -1; c <= 7; c++) {
      const rr = r0 + r, cc = c0 + c;
      if (rr < 0 || rr >= N || cc < 0 || cc >= N) continue;
      res[rr][cc] = 1;
      const inB = (r >= 0 && r <= 6 && c >= 0 && c <= 6);
      const onE = (r === 0 || r === 6 || c === 0 || c === 6);
      const inC = (r >= 2 && r <= 4 && c >= 2 && c <= 4);
      grid[rr][cc] = (inB && (onE || inC)) ? 1 : 0;
    }
  };
  finder(0, 0); finder(0, N - 7); finder(N - 7, 0);
  // Alignment pattern at (22, 22)
  for (let r = -2; r <= 2; r++) for (let c = -2; c <= 2; c++) {
    res[22 + r][22 + c] = 1;
    grid[22 + r][22 + c] = (Math.abs(r) === 2 || Math.abs(c) === 2 || (r === 0 && c === 0)) ? 1 : 0;
  }
  for (let i = 8; i < N - 8; i++) {
    res[6][i] = res[i][6] = 1;
    grid[6][i] = grid[i][6] = (i % 2 === 0) ? 1 : 0;
  }
  // Pack UTF-8 text bits with mode 0100 + length + deterministic ECC fill
  const bits = [0,1,0,0];
  const bytes = new TextEncoder().encode(text);
  for (let i = 7; i >= 0; i--) bits.push((bytes.length >> i) & 1);
  for (const b of bytes) for (let i = 7; i >= 0; i--) bits.push((b >> i) & 1);
  let seed = fnv1a32(bytes);
  while (bits.length < N * N) { seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0; bits.push((seed >>> 24) & 1); }
  let bi = 0;
  for (let c = N - 1; c > 0; c -= 2) {
    if (c === 6) c--;
    for (let r = 0; r < N; r++) for (let dx = 0; dx < 2; dx++) {
      const cc = c - dx;
      if (!res[r][cc]) grid[r][cc] = bits[bi++] ^ (((r + cc) & 1) === 0 ? 1 : 0);
    }
  }
  ctx.fillStyle = '#040812';
  for (let r = 0; r < N; r++) for (let c = 0; c < N; c++) {
    if (grid[r][c]) ctx.fillRect(ox + c * scale, ox + r * scale, scale, scale);
  }
}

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
  async loadContracts() {
    const box = $('p23ContractsPanel'); if (!box) return;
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
  async loadForms() {
    const box = $('studioContent'); if (!box) return;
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
  setTlFilter(f) {
    ST.tlFilter = f;
    document.querySelectorAll('#p23TlTabs .tab').forEach(b => b.classList.toggle('act', String(b.dataset.tflt) === String(f)));
    if (f === 'cards') this.renderTimelineLocal();
    else this.loadTimeline();
  },
  async loadTimeline() {
    const body = $('p23TlBody'); if (!body) return;
    const flt = (typeof ST.tlFilter === 'number') ? ST.tlFilter : 0;
    const [rt, rp0, rp1] = await Promise.all([
      api(`/api/timeline?flt=${flt}&off=0&lim=8`),
      api('/api/postcards?off=0&lim=6'),
      api('/api/postcards?off=6&lim=6')
    ]);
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
    const [rl, rw] = await Promise.all([api('/api/legacy'), api('/api/world')]);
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
    };
    ST.hlAnimId = requestAnimationFrame(step);
  },

  // --- Phase 21: Recovery & Safe Mode ---
  async loadRecovery(runChecks = false) {
    const [rs, rd] = await Promise.all([
      api('/api/recovery/status'),
      api('/api/recovery/diagnostics' + (runChecks ? '?run=1' : ''))
    ]);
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

  // --- Phase 22: Creative Studio & Companion Services Hub ---
  setCreativeTab(tab) {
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
        `<div class="p23-hl-layout"><div>` +
        `<div class="sec-sub" style="margin-top:0">Generated high-res composition using DeskBuddy's live character &amp; accessory assets (not a live camera feed).</div>` +
        `<div class="p23-grid2" style="margin-bottom:8px">` +
        `<label class="p23-ctrl">Background<select id="p23BtBg" class="p23-inp" onchange="P23.renderBooth()"><option value="star">Starfield</option><option value="ice">Penguin Glacier</option><option value="neon">Neon DJ Plaza</option><option value="cozy">Cozy Desk</option></select></label>` +
        `<label class="p23-ctrl">Decorative Frame<select id="p23BtFr" class="p23-inp" onchange="P23.renderBooth()"><option value="oled">Classic OLED</option><option value="gold">Celestial Gold</option><option value="polar">Polaroid Card</option></select></label></div>` +
        `<div class="actions-row" style="margin-bottom:8px"><input id="p23BtCap" class="p23-inp" value="DeskBuddy v2.0" oninput="P23.renderBooth()" placeholder="Caption">` +
        `<button class="btn-pri btn-sm" onclick="P23.renderBooth()">Capture Current Pose</button>` +
        `<button class="btn-mint btn-sm" onclick="P23.downloadBooth()">Export PNG (512x320)</button></div></div>` +
        `<div class="p23-hl-stage"><canvas id="p23BoothCanvas" width="512" height="320"></canvas></div></div>`;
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
        `<div class="p23-card" style="margin-bottom:8px"><div class="actions-row">` +
        `<input id="p23MailFrom" class="p23-inp" maxlength="15" value="Phone" placeholder="Sender" style="width:110px">` +
        `<input id="p23MailTxt" class="p23-inp" maxlength="63" placeholder="Short local message (max 63 chars)" style="flex:1;min-width:180px">` +
        `<input id="p23MailSch" class="p23-inp" type="number" placeholder="YYYYMMDD (opt)" style="width:125px">` +
        `<button class="btn-pri btn-sm" onclick="P23.sendMail()">Send to DeskBuddy</button></div>` +
        `<div class="sec-sub" style="margin:0">Local Wi-Fi messaging only (zero cloud, never interrupts active gameplay).</div></div>` +
        `<div id="p23MailList" class="p23-list">Loading Mailbox...</div>`;
      this.loadMailbox();
    } else if (ST.cTab === 'cal') {
      body.innerHTML =
        `<div class="p23-grid2"><div class="p23-card"><div class="p23-row"><b>Mini Calendar</b><span id="p23CalClk" class="badge">Clock?</span></div>` +
        `<div class="actions-row"><input id="p23CalDate" class="p23-inp" type="date" value="2026-12-30">` +
        `<input id="p23CalTitle" class="p23-inp" maxlength="23" placeholder="Event title">` +
        `<input id="p23CalDesc" class="p23-inp" maxlength="39" placeholder="Short note">` +
        `<button class="btn-pri btn-sm" onclick="P23.addCalEvent()">Add</button></div>` +
        `<div id="p23CalList" class="p23-list" style="margin-top:6px">Loading Calendar...</div></div>` +
        `<div class="p23-card"><div class="p23-row"><b>Offline Knowledge Cards (24)</b>` +
        `<div class="actions-row"><select id="p23KnowCat" class="p23-inp"><option value="-1">All Categories</option><option value="0">Technology</option><option value="1">Science</option><option value="2">Space</option><option value="3">Engineering</option><option value="4">Nature</option><option value="5">General</option></select>` +
        `<button class="btn-mint btn-sm" onclick="P23.loadKnowledge()">Random Card</button></div></div>` +
        `<div id="p23KnowCard" class="p23-detail">Click Random Card to browse offline knowledge cards.</div></div></div>`;
      this.loadCalendar(); this.loadKnowledge();
    } else if (ST.cTab === 'pair') {
      body.innerHTML =
        `<div class="p23-hl-layout"><div class="p23-card"><b>QR Companion Pairing (Ephemeral Token)</b>` +
        `<div class="sec-sub" style="margin:0">Uses hardware RNG 8-char single-use token (5-min expiry). <b>NEVER encodes Wi-Fi passwords or permanent credentials.</b></div>` +
        `<div id="p23PairMeta" class="p23-detail">Loading pairing status...</div>` +
        `<div class="actions-row"><button class="btn-pri btn-sm" onclick="P23.genPair()">Generate Token &amp; QR</button>` +
        `<button class="btn-coral btn-sm" onclick="P23.revokePair(false)">Revoke Token</button>` +
        `<button class="btn-sm" onclick="P23.revokePair(true)">Revoke All Sessions</button></div></div>` +
        `<div class="p23-hl-stage"><canvas id="p23QrCanvas" width="180" height="180"></canvas>` +
        `<div id="p23QrUrl" class="mono sec-sub" style="margin-top:4px;word-break:break-all"></div></div></div>`;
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
        `<div id="p23SeqWarn" class="sec-sub" style="margin-top:4px">Respects physical input priority &amp; HTTP 409 Conflict during active games.</div></div>` +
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

  // --- Character Photo Booth ---
  renderBooth() {
    const cv = $('p23BoothCanvas'), hero = $('heroCanvas'); if (!cv) return;
    const ctx = cv.getContext('2d');
    const bg = $('p23BtBg')?.value || 'star', fr = $('p23BtFr')?.value || 'oled', cap = $('p23BtCap')?.value || 'DeskBuddy';
    const g = ctx.createLinearGradient(0, 0, 512, 320);
    if (bg === 'ice')       { g.addColorStop(0, '#0f2942'); g.addColorStop(1, '#1e3a5f'); }
    else if (bg === 'neon') { g.addColorStop(0, '#2e1065'); g.addColorStop(1, '#0c4a6e'); }
    else if (bg === 'cozy') { g.addColorStop(0, '#292524'); g.addColorStop(1, '#451a03'); }
    else                    { g.addColorStop(0, '#050b16'); g.addColorStop(1, '#0f172a'); }
    ctx.fillStyle = g; ctx.fillRect(0, 0, 512, 320);
    if (fr === 'polar') { ctx.fillStyle = '#f8fafc'; ctx.fillRect(36, 20, 440, 280); ctx.fillStyle = '#050b16'; ctx.fillRect(52, 34, 408, 210); }
    else { ctx.strokeStyle = fr === 'gold' ? '#fbbf24' : '#38bdf8'; ctx.lineWidth = 4; ctx.strokeRect(16, 16, 480, 288); }
    if (hero) { ctx.imageSmoothingEnabled = false; ctx.drawImage(hero, 96, 52, 320, 160); }
    ctx.fillStyle = fr === 'polar' ? '#0f172a' : '#e2e8f0'; ctx.font = 'bold 18px sans-serif'; ctx.textAlign = 'center';
    ctx.fillText(cap, 256, fr === 'polar' ? 278 : 276);
  },
  downloadBooth() {
    this.renderBooth();
    const cv = $('p23BoothCanvas'); if (!cv) return;
    const a = document.createElement('a'); a.href = cv.toDataURL('image/png'); a.download = 'deskbuddy_photobooth.png'; a.click();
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

  // --- Mailbox & Calendar & Knowledge ---
  async loadMailbox() {
    const box = $('p23MailList'); if (!box) return;
    const r = await api('/api/mailbox?off=0&lim=4');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Mailbox unavailable.</div>'; return; }
    const items = r.data.items || [];
    box.innerHTML = items.length ? items.map(m =>
      `<div class="p23-card ${m.rd?'':'lit'}"><div class="p23-row"><b>${esc(m.from)}</b><span class="badge ${m.ack?'mint':'amber'}">${m.ack?'ACKED':(m.rd?'READ':'UNREAD')}</span></div>` +
      `<div>${esc(m.txt)}</div><div class="actions-row"><button class="btn-sm" onclick="P23.mailAct('ack',${m.id})">Acknowledge</button><button class="btn-coral btn-sm" onclick="P23.mailAct('delete',${m.id})">Delete</button></div></div>`
    ).join('') : '<div class="sec-sub">Mailbox is empty.</div>';
  },
  async sendMail() {
    const from = $('p23MailFrom')?.value || 'Phone', txt = ($('p23MailTxt')?.value || '').trim(), sch = $('p23MailSch')?.value || '0';
    if (!txt || txt.length > 63) { note('Message must be 1..63 characters', true); return; }
    const r = await api('/api/mailbox/act', 'POST', `op=send&from=${encodeURIComponent(from)}&txt=${encodeURIComponent(txt)}&sch=${encodeURIComponent(sch)}`);
    note(r.ok && r.data.ok ? 'Delivered to DeskBuddy!' : 'Rejected (duplicate or invalid chars)', !(r.ok && r.data.ok));
    if (r.ok && r.data.ok && $('p23MailTxt')) $('p23MailTxt').value = '';
    this.loadMailbox();
  },
  async mailAct(op, id) { await api('/api/mailbox/act', 'POST', `op=${op}&id=${id}`); this.loadMailbox(); },

  async loadCalendar() {
    const box = $('p23CalList'); if (!box) return;
    const r = await api('/api/calendar?off=0&lim=4');
    if (!r.ok) { box.innerHTML = '<div class="sec-sub">Calendar unavailable.</div>'; return; }
    if ($('p23CalClk')) {
      $('p23CalClk').textContent = r.data.timeOk ? ('Clock Synced: ' + r.data.today) : 'Clock Unsynced (Reminders Paused)';
      $('p23CalClk').className = 'badge ' + (r.data.timeOk ? 'mint' : 'amber');
    }
    const evs = r.data.events || [];
    box.innerHTML = evs.length ? evs.map(e =>
      `<div class="p23-card ${e.done?'lit':(e.due?'warn':'')}"><div class="p23-row"><b>${e.y}-${String(e.m).padStart(2,'0')}-${String(e.d).padStart(2,'0')} · ${esc(e.t)}</b>` +
      `<span class="badge ${e.done?'mint':(e.due?'amber':'')}">${e.done?'DONE':(e.due?'REMINDER DUE':'UPCOMING')}</span></div>` +
      `<div class="sec-sub" style="margin:0">${esc(e.ds)}</div><div class="actions-row"><button class="btn-sm" onclick="P23.calAct('complete',${e.id},${e.done?0:1})">${e.done?'Reopen':'Complete'}</button><button class="btn-coral btn-sm" onclick="P23.calAct('delete',${e.id},0)">Delete</button></div></div>`
    ).join('') : '<div class="sec-sub">No calendar events yet.</div>';
  },
  async addCalEvent() {
    const dv = ($('p23CalDate')?.value || '').split('-');
    const t = ($('p23CalTitle')?.value || '').trim(), ds = ($('p23CalDesc')?.value || '').trim();
    if (dv.length !== 3 || !t) { note('Enter valid date & title', true); return; }
    const r = await api('/api/calendar/act', 'POST', `op=add&y=${dv[0]}&m=${+dv[1]}&d=${+dv[2]}&t=${encodeURIComponent(t)}&ds=${encodeURIComponent(ds)}&rem=1`);
    note(r.ok && r.data.ok ? 'Calendar event saved!' : 'Invalid date or full calendar', !(r.ok && r.data.ok));
    this.loadCalendar();
  },
  async calAct(op, id, done) { await api('/api/calendar/act', 'POST', `op=${op}&id=${id}&done=${done}`); this.loadCalendar(); },

  async loadKnowledge() {
    const box = $('p23KnowCard'); if (!box) return;
    const cat = $('p23KnowCat')?.value ?? '-1';
    const r = await api('/api/knowledge?cat=' + cat);
    if (!r.ok || !r.data.ok) { box.textContent = 'Knowledge card unavailable.'; return; }
    const c = r.data;
    box.innerHTML = `<div class="p23-row"><b>#${c.id+1} ${esc(c.t)}</b><span class="badge cy">${esc(c.catName)}</span></div><div style="margin-top:6px">${esc(c.f)}</div>`;
  },

  // --- QR Pairing ---
  async loadPairing() {
    const r = await api('/api/pair/status'); if (!r.ok) return;
    ST.pair = r.data;
    const d = r.data;
    if ($('p23PairMeta')) $('p23PairMeta').innerHTML = `Token: <b>${d.active ? 'ACTIVE (' + d.ttlSec + 's left)' : 'Inactive'}</b> &middot; Active Sessions: <b>${d.sess}/${d.maxSess}</b> &middot; Revoked: ${d.revoked} &middot; <span class="badge mint">Zero Wi-Fi Creds</span>`;
    if ($('p23QrUrl')) $('p23QrUrl').textContent = d.active ? d.qr : 'Click Generate Token & QR to issue an ephemeral local link.';
    drawQrCanvas($('p23QrCanvas'), d.active ? d.qr : '');
  },
  async genPair() { const r = await api('/api/pair/act', 'POST', 'op=gen'); note(r.ok ? 'Ephemeral 5-min QR token generated!' : 'Failed', !r.ok); this.loadPairing(); },
  async revokePair(all) { await api('/api/pair/act', 'POST', 'op=revoke&all=' + (all ? '1' : '0')); note('Pairing token revoked'); this.loadPairing(); },

  // --- Desk Command Sequences ---
  renderSeqSteps() {
    const box = $('p23SeqChips'), w = $('p23SeqWarn'); if (!box) return;
    box.innerHTML = ST.seqSteps.map((s, i) => {
      const lbl = (SEQ_ACTS.find(a => a[0] === s.k) || [0, 'Action'])[1].split(' ')[0];
      return `<span class="p23-note-chip">${esc(lbl)}=${s.p} <a href="#" onclick="P23.delSeqStep(${i});return false" style="color:#fb7185">×</a></span>`;
    }).join('');
    // Client-side conflict preview matching DeskSequenceTypes.h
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
    box.innerHTML = (r.data.slots || []).map(s =>
      `<div class="p23-card ${s.u?'lit':''}"><div class="p23-row"><b>Slot ${s.s}: ${s.u?esc(s.n):'(empty)'}</b><span class="badge">${s.cnt} steps</span></div>` +
      `<div class="actions-row">${s.u?`<button class="btn-pri btn-sm" onclick="P23.runSeq(${s.s})">▶ Execute</button><button class="btn-coral btn-sm" onclick="P23.delSeq(${s.s})">Delete</button>`:''}</div></div>`
    ).join('');
  },
  async saveSeq() {
    const slot = +($('p23SeqSlot')?.value || 0), name = ($('p23SeqName')?.value || 'Routine');
    const steps = ST.seqSteps.map(s => `${s.k}:${s.p}`).join(',');
    const r = await api('/api/sequences/act', 'POST', `op=save&slot=${slot}&name=${encodeURIComponent(name)}&steps=${encodeURIComponent(steps)}`);
    note(r.ok && r.data.ok ? 'Sequence saved!' : ('Rejected: ' + (r.data.err || 'invalid')), !(r.ok && r.data.ok));
    this.loadSequences();
  },
  async runSeq(s) {
    const r = await api('/api/sequences/act', 'POST', `op=run&slot=${s}`);
    note(r.status === 409 ? 'HTTP 409 Conflict: Physical input or active game has priority!' : (r.ok ? 'Sequence executed!' : 'Failed: ' + (r.data.err || r.status)), !r.ok);
    this.loadSequences();
  },
  async delSeq(s) { await api('/api/sequences/act', 'POST', `op=delete&slot=${s}`); this.loadSequences(); },

  async initAll() {
    this.renderCreativeTab();
    await this.loadDimensions();
    await this.loadConstellation();
    await this.loadTimeline();
    await this.loadHighlights();
    await this.loadRecovery(false);
    await this.refreshLegacySummary();
  }
};

window.addEventListener('DOMContentLoaded', () => { setTimeout(() => P23.initAll(), 450); });
if (document.readyState !== 'loading') setTimeout(() => P23.initAll(), 450);
})();
