(function(){
'use strict';

// ===== CATALOG METADATA (100% MATCHED TO ACTUAL FIRMWARE) =====
const EMOS = [
  {id:0,n:'Normal',cat:'Idle',d:'Iconic curious gaze & natural blinking'},
  {id:1,n:'Happy',cat:'Happy',d:'Warm smiling eyes & joyful bounce'},
  {id:2,n:'Love / Cuddle',cat:'Happy',d:'Twin glowing hearts during petting'},
  {id:3,n:'Annoyed',cat:'Angry',d:'Flat furrowed lid & unimpressed look'},
  {id:4,n:'Angry',cat:'Angry',d:'Sharp angled brows & fiery glare'},
  {id:5,n:'Sad',cat:'Sad',d:'Drooping eyes & gentle falling tear'},
  {id:6,n:'Surprised',cat:'Reactions',d:'Wide open eyes & startled pop'},
  {id:7,n:'Sleepy',cat:'Sleepy',d:'Heavy cozy eyelids & floating zZ'},
  {id:8,n:'Suspicious',cat:'Reactions',d:'Narrow side-eye scanning quietly'},
  {id:9,n:'Dizzy',cat:'Reactions',d:'Spinning spiral pupils after shaking'},
  {id:10,n:'Wink',cat:'Happy',d:'Playful single-eye wink & grin'},
  {id:11,n:'Starry',cat:'Evolution',d:'Sparkling star-struck wonder eyes'},
  {id:12,n:'Cool',cat:'Special',d:'Sleek pixel shades & chill vibe'},
  {id:13,n:'Shy',cat:'Reactions',d:'Rosy cheek blush & timid glance'}
];

const SCENES = [
  {id:1,n:'Reading Book',cat:'Idle',d:'Scanning pages quietly'},
  {id:2,n:'Workout Mode',cat:'Special',d:'Pumping pixel dumbbells'},
  {id:3,n:'Coffee Break',cat:'Idle',d:'Steaming warm mug'},
  {id:4,n:'Music Vibe',cat:'Special',d:'Grooving with floating notes'},
  {id:5,n:'Night Sleep',cat:'Sleepy',d:'Moonlit deep slumber zZ'},
  {id:6,n:'Gamer Mode',cat:'Special',d:'Locked in on gamepad'},
  {id:7,n:'Hacker Code',cat:'Special',d:'Scrolling terminal lines'},
  {id:8,n:'Chef Flipping',cat:'Happy',d:'Tossing a pixel pan'},
  {id:9,n:'Pizza Time',cat:'Happy',d:'Hot slice celebration'},
  {id:10,n:'Rainy Cozy',cat:'Sad',d:'Soft falling rain indoors'},
  {id:11,n:'Sunny Beach',cat:'Happy',d:'Bright sun & cool shades'},
  {id:12,n:'Space Rocket',cat:'Evolution',d:'Blasting across stars'},
  {id:13,n:'Heartbeat Love',cat:'Happy',d:'Pulsing ECG love wave'},
  {id:14,n:'Zen Meditate',cat:'Idle',d:'Calm floating zen breath'},
  {id:15,n:'Party Confetti',cat:'Happy',d:'Popping celebration sparks'},
  {id:16,n:'Spooky Ghost',cat:'Secret',d:'Playful floating boo'},
  {id:17,n:'Power Charge',cat:'Special',d:'Rising energy lightning'},
  {id:18,n:'DJ Party',cat:'Special',d:'Headphones & beat bounce'},
  {id:19,n:'Vinyl Scratch',cat:'Special',d:'Spinning turntable record'},
  {id:20,n:'Equalizer Wave',cat:'Special',d:'Live rhythmic EQ bars'},
  {id:21,n:'Laser Pulse',cat:'Special',d:'Sweeping stage lasers'},
  {id:22,n:'Cassette Spin',cat:'Special',d:'Retro dual-reel tape'},
  {id:23,n:'Retro Scope',cat:'Special',d:'Classic CRT oscilloscope'},
  {id:24,n:'Dancing Robot',cat:'Happy',d:'Groovy pixel bot dance'},
  {id:25,n:'Neon City',cat:'Evolution',d:'Cyber skyline pulse'},
  {id:26,n:'Ocean Wave',cat:'Idle',d:'Rolling pixel tide'},
  {id:27,n:'Shooting Stars',cat:'Secret',d:'Wishing meteor streaks'},
  {id:28,n:'Retro Game',cat:'Special',d:'Classic arcade pixel loop'}
];

const ANIS = [
  {id:0,n:'Penguin Winter',cat:'Animals',d:'Signature cozy scarf & playing penguins'},
  {id:1,n:'Penguin Parade',cat:'Animals',d:'Four penguins march & slip comically'},
  {id:2,n:'Penguin Dance',cat:'Animals',d:'Waving penguin duo grooving together'},
  {id:3,n:'Sleepy Penguin',cat:'Sleepy',d:'Curled moonlit penguin snoring zZ'},
  {id:4,n:'Curious Cat',cat:'Animals',d:'Playful kitty batting yarn beside eyes'},
  {id:5,n:'Happy Puppy',cat:'Animals',d:'Floppy-eared pup trotting & wagging'},
  {id:6,n:'Bunny Meadow',cat:'Animals',d:'Tall-eared rabbit hopping across hills'},
  {id:7,n:'Forest Friends',cat:'Secret',d:'Owl, Fox, Duck & waving Bear cameo'}
];

const G1P = [
  {id:0,n:'Flappy Bird',d:'Tap GPIO4 to flap through tight pipes',ctrl:'TAP: Flap',diff:'Medium',modMask:0x3B},
  {id:1,n:'Chrome Dino',d:'Leap over speeding desert cacti',ctrl:'TAP: Jump',diff:'Easy',modMask:0x3B},
  {id:2,n:'Ping Pong 1P',d:'Classic rally vs adaptive CPU paddle',ctrl:'HOLD: Up / REL: Down',diff:'Medium',modMask:0x3F},
  {id:3,n:'Snake',d:'Grow longer without hitting walls or tail',ctrl:'TAP: Right / HOLD: Left',diff:'Hard',modMask:0x3B},
  {id:4,n:'Breakout',d:'Smash brick rows with crisp bounce angles',ctrl:'HOLD: Right / REL: Left',diff:'Medium',modMask:0x3F},
  {id:5,n:'Space Blaster',d:'Auto-fire starfighter dodging alien waves',ctrl:'HOLD: Right / REL: Left',diff:'Medium',modMask:0x3F},
  {id:6,n:'Meteor Dodge',d:'Weave through falling asteroid storms',ctrl:'HOLD: Right / REL: Left',diff:'Hard',modMask:0x3F},
  {id:7,n:'Reaction Test',d:'Tap the millisecond NOW! flashes on screen',ctrl:'TAP ON FLASH',diff:'Reflex',modMask:0x01,isMs:true},
  {id:8,n:'DJ Beat Drop',d:'Hit the rhythm ring in time with BPM',ctrl:'TAP ON BEAT RING',diff:'Rhythm',modMask:0x1B},
  {id:9,n:'Tennis 1P',d:'Court lob physics & 0/15/30/40 scoring',ctrl:'HOLD: Up / REL: Down',diff:'Medium',modMask:0x3F},
  {id:10,n:'Memory Seq',d:'Repeat growing Left/Right visual & audio cues',ctrl:'L: Touch G4 / R: Btn G5',diff:'Brain',modMask:0x01}
];

const G2P = [
  {id:0,n:'Reflex Duel',d:'Fastest draw on signal wins the round',ctrl:'P1: G4 / P2: G5',diff:'Reflex'},
  {id:1,n:'Tug-of-War',d:'Rapid-tap mash battle across the center line',ctrl:'P1: G4 / P2: G5',diff:'Speed'},
  {id:2,n:'Beat Tap',d:'Head-to-head rhythm accuracy showdown',ctrl:'P1: G4 / P2: G5',diff:'Rhythm'},
  {id:3,n:'DJ Deck Clash',d:'Dual turntable meter battle to the drop',ctrl:'P1: G4 / P2: G5',diff:'DJ'},
  {id:4,n:'Ping Pong 2P',d:'Two-player local paddle duel on OLED',ctrl:'P1: G4 / P2: G5',diff:'Versus'},
  {id:5,n:'Air Hockey',d:'High-speed rink strikes & goalie blocks',ctrl:'P1: G4 / P2: G5',diff:'Fast'},
  {id:6,n:'Neon Volley',d:'Arcade net volley with bouncy gravity arc',ctrl:'P1: G4 / P2: G5',diff:'Skill'},
  {id:7,n:'Tennis 2P',d:'Full 0/15/30/40 court duel with flips',ctrl:'P1: G4 / P2: G5',diff:'Versus'}
];

const BOSS_META = [
  {id:0,n:'Glitch Bug',tag:'Pixel Swarm',hp:60,xp:60,req:'Always Unlocked',d:'Fast glitch drone firing swarm bolts.'},
  {id:1,n:'Frost Golem',tag:'Ice Titan',hp:90,xp:90,req:'Beat Glitch Bug or Buddy Bot',d:'Armored glacier guardian throwing icicles.'},
  {id:2,n:'Mega DJ Bot',tag:'Bass Overlord',hp:120,xp:130,req:'Beat Frost Golem or Elite Bot',d:'Dual-turntable titan unleashing bass waves.'}
];

const CUPS = [
  {id:1,n:'1P 3-Round Cup',d:'Three calibrated Solo rounds (+45 XP)',tag:'1P · 3 Rounds',url:'/api/arcade/start?f=1'},
  {id:2,n:'1P 5-Round Grand Prix',d:'Endurance 5-game championship (+75 XP)',tag:'1P · 5 Rounds',url:'/api/arcade/start?f=2'},
  {id:3,n:'2P Versus Cup',d:'Best-of-3 head-to-head P1 vs P2 cup (+45 XP)',tag:'2P · 3 Rounds',url:'/api/arcade/start?f=3'},
  {id:4,n:'Boss Rush Gauntlet',d:'All 3 bosses back-to-back speedrun (+75 XP)',tag:'3 Bosses',url:'/api/arcade/start?f=4'}
];

const MODS = [
  {id:0,n:'Classic',d:'Standard rules (1.0x) — saves normal high scores',pct:'100%'},
  {id:1,n:'Speed Rush',d:'1.38x fast physics — separate modified record',pct:'135%'},
  {id:2,n:'Reverse Ctrl',d:'Flipped hold-paddle controls (compatible games)',pct:'140%'},
  {id:3,n:'One-Life',d:'Single miss = instant Game Over challenge',pct:'150%'},
  {id:4,n:'Random Diff',d:'Dynamic pace shifts every 4 seconds',pct:'130%'},
  {id:5,n:'Survival',d:'Endless progressive +4%/sec speed ramp',pct:'145%'},
  {id:6,n:'Boss Rush',d:'3-Boss consecutive gauntlet ruleset',pct:'160%'}
];

const THMS = [
  {id:0,n:'Classic',req:'Baby+',d:'Clean minimal DeskBuddy OLED frame',pal:['#040a10','#35f3ff','#10253c']},
  {id:1,n:'Winter Ice',req:'Baby+',d:'Corner icicles & drifting snowfall',pal:['#04101c','#9beeff','#275c7a']},
  {id:2,n:'Forest',req:'Baby+',d:'Corner pine trees & warm fireflies',pal:['#06140f','#4df2b2','#1b4d39']},
  {id:3,n:'Space',req:'Buddy+',d:'Twinkling starfield & orbiting moon',pal:['#080718','#b399ff','#2e245c']},
  {id:4,n:'Retro',req:'Elite+',d:'Arcade CRT corner brackets & ticks',pal:['#120b05','#ffb84d','#543312']}
];

const ACCS = [
  {id:0,n:'None',req:'Baby+',d:'Clean iconic DeskBuddy face'},
  {id:1,n:'Winter Scarf',req:'Baby+',d:'Cozy woven scarf with fluttering fringe'},
  {id:2,n:'Winter Beanie',req:'Baby+',d:'Knitted winter hat with pom-pom'},
  {id:3,n:'Shades',req:'Baby+',d:'Sleek pixel sunglasses across eyes'},
  {id:4,n:'DJ Phones',req:'Buddy+',d:'Studio DJ headphones & headband'},
  {id:5,n:'Elite Crown',req:'Elite+',d:'Floating pixel crown for Elite Bots'}
];

const EYES = [
  {id:0,n:'Classic',req:'Baby+',d:'Iconic glossy circular DeskBuddy eyes'},
  {id:1,n:'Sparkle',req:'Baby+',d:'Twinkling cross-star corner glints'},
  {id:2,n:'Cozy',req:'Baby+',d:'Warm relaxed half-lids for chill vibes'},
  {id:3,n:'Cyber',req:'Buddy+',d:'Crisp sweeping visor scanline'},
  {id:4,n:'Royal',req:'Elite+',d:'Center starlight shimmer crest'}
];

const PERS = [
  {id:0,n:'Playful',d:'Energetic, bouncy & fun reactions',emo:1},
  {id:1,n:'Focused',d:'Calm, minimal & deep-work friendly',emo:0},
  {id:2,n:'Sleepy',d:'Slow, cozy & late-night peaceful',emo:7},
  {id:3,n:'Competitive',d:'Hype, fierce & score-driven',emo:12}
];

const WORLDS = [
  {id:0,n:'Cozy Meadow',sec:'Golden Butterfly',req:'Always Open',d:'Sunny meadow with Cat, Puppy & Bunny.'},
  {id:1,n:'Penguin Glacier',sec:'Polar Aurora',req:'2 Achievements or Buddy Bot',d:'Frozen ice floes with playing penguins.'},
  {id:2,n:'Whisper Woods',sec:'Firefly Grove',req:'4 Achievements or Buddy Bot',d:'Forest clearing with Owl, Fox, Duck & Bear.'},
  {id:3,n:'Neon DJ Plaza',sec:'Laser Encore',req:'1 Boss or 5 Games',d:'Pulsing dancefloor & DJ Penguin turntable.'},
  {id:4,n:'Starlight Peak',sec:'Comet Wish',req:'Elite Bot or All 3 Bosses',d:'High observatory under shooting stars.'}
];

const LRCS = ['Amal Hayati','Hob Eh','El Hob Kollo','Laylat Hob','Tamally Maak','El Hawa Sultan','Mohtag','Wahashtini'];

// ===== LIVE STATE =====
const S = {
  online: false,
  status: null,
  custom: null,
  prog: null,
  boss: null,
  world: null,
  arcade: null,
  animCat: 'All',
  arcadeTab: '1p',
  studioTab: 'thm',
  preview: null, // {kind:'cust'|'emo'|'scene'|'ani', thm?, acc?, eye?, emo?, scene?, ani?, label}
  modal: null
};

const $ = id => document.getElementById(id);
let toastTimer = null;
function toast(msg, cls){
  const el = $('toast');
  el.textContent = msg;
  el.className = 'toast show ' + (cls || '');
  clearTimeout(toastTimer);
  toastTimer = setTimeout(() => el.classList.remove('show'), 3200);
}

// ===== 128x64 OLED PIXEL RENDERER (FAITHFUL TO ACTUAL FIRMWARE) =====
const PX_COL = ['#35f3ff','#9beeff','#4df2b2','#b8a0ff','#ffbe55'];
function getPxColor(thmId){ return PX_COL[(thmId || 0) % PX_COL.length]; }

function clearOled(ctx){
  ctx.fillStyle = '#040a10';
  ctx.fillRect(0, 0, 128, 64);
}

function drawSprite(ctx, key, x, y, flipX, col){
  const sp = window.DB_SPRITES && window.DB_SPRITES[key];
  if (!sp) return;
  const [w, h, bytes] = sp;
  const rowBytes = (w + 7) >> 3;
  ctx.fillStyle = col || '#35f3ff';
  for (let r = 0; r < h; r++) {
    for (let c = 0; c < w; c++) {
      const b = bytes[r * rowBytes + (c >> 3)];
      if (b & (0x80 >> (c & 7))) {
        const dx = flipX ? (x + (w - 1 - c)) : (x + c);
        ctx.fillRect(dx | 0, (y + r) | 0, 1, 1);
      }
    }
  }
}

function fillCircle(ctx, cx, cy, r, col){
  ctx.fillStyle = col;
  ctx.beginPath();
  ctx.arc(cx, cy, r, 0, Math.PI * 2);
  ctx.fill();
}
function strokeCircle(ctx, cx, cy, r, col){
  ctx.strokeStyle = col; ctx.lineWidth = 1.2;
  ctx.beginPath(); ctx.arc(cx, cy, r, 0, Math.PI * 2); ctx.stroke();
}

// Exact Winter Scarf geometry matching PenguinWinterScene.h::drawCozyWinterScarf()
function drawWinterScarf(ctx, cx, topY, halfW, height, t, col){
  const sy = topY + Math.round(Math.sin(t * 2.4) * 0.9);
  for (let dx = -halfW; dx <= halfW; dx++) {
    const norm = dx / halfW;
    const rim = Math.round(-2.5 * norm * norm + Math.cos(dx * 0.35) * 0.8);
    const y0 = sy + rim;
    const colH = Math.max(4, height - rim);
    ctx.fillStyle = '#040a10';
    ctx.fillRect(cx + dx, y0, 1, colH);
    ctx.fillStyle = col;
    ctx.fillRect(cx + dx, y0, 1, 1);
    if (dx & 1) ctx.fillRect(cx + dx, y0 + 1, 1, 1);
    if (y0 + colH - 1 < 64) ctx.fillRect(cx + dx, y0 + colH - 1, 1, 1);
    for (let py = y0 + 3; py < y0 + colH - 1 && py < 64; py++) {
      const fold = (Math.abs(dx) === halfW - 1) || (Math.abs(dx) === (halfW >> 1));
      const knit = (((dx + py) & 3) === 0);
      if (fold || knit) ctx.fillRect(cx + dx, py, 1, 1);
    }
  }
  const kx = cx + halfW - 5, ky = sy + 2;
  ctx.fillStyle = '#040a10'; ctx.fillRect(kx - 2, ky, 7, 7);
  ctx.strokeStyle = col; ctx.lineWidth = 1; ctx.strokeRect(kx - 1.5, ky + 0.5, 6, 6);
  const fl = Math.round(Math.sin(t * 5.2) * 2.2);
  ctx.beginPath();
  ctx.moveTo(kx + 3, ky + 4); ctx.lineTo(Math.min(124, kx + 12 + (fl >> 1)), Math.min(61, ky + 12));
  ctx.moveTo(kx + 4, ky + 3); ctx.lineTo(Math.min(125, kx + 13 + (fl >> 1)), Math.min(60, ky + 11));
  ctx.stroke();
}

function drawThemeOverlay(ctx, thmId, t, col){
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1;
  if (thmId === 1) { // Winter Ice
    ctx.fillRect(2, 3, 1, 5); ctx.fillRect(5, 3, 1, 7);
    ctx.fillRect(125, 3, 1, 6); ctx.fillRect(122, 3, 1, 4);
    for (let i = 0; i < 8; i++) {
      const sx = (127 - Math.floor((t * (22 + i * 3) + i * 19) % 128));
      const sy = 5 + Math.floor((t * (16 + i * 2) + i * 11) % 55);
      ctx.fillRect(sx, sy, 1, 1);
    }
  } else if (thmId === 2) { // Forest
    ctx.beginPath();
    ctx.moveTo(7,50); ctx.lineTo(2,62); ctx.lineTo(12,62); ctx.closePath();
    ctx.moveTo(120,50); ctx.lineTo(115,62); ctx.lineTo(125,62); ctx.closePath();
    ctx.stroke();
    if (Math.floor(t * 3) & 1) {
      fillCircle(ctx, 14 + Math.sin(t * 2) * 3, 44, 1.2, col);
      fillCircle(ctx, 112, 42 + Math.cos(t * 2.5) * 3, 1.2, col);
    }
  } else if (thmId === 3) { // Space
    ctx.fillRect(10, 54, 1, 1); ctx.fillRect(118, 12, 1, 1);
    if (Math.floor(t * 2.5) & 1) { ctx.fillRect(6, 12, 2, 2); ctx.fillRect(121, 50, 2, 2); }
    strokeCircle(ctx, 12 + Math.cos(t * 1.8) * 4, 18 + Math.sin(t * 1.8) * 4, 2.2, col);
  } else if (thmId === 4) { // Retro
    ctx.fillRect(1, 2, 7, 1); ctx.fillRect(1, 2, 1, 7);
    ctx.fillRect(120, 2, 7, 1); ctx.fillRect(126, 2, 1, 7);
    ctx.fillRect(1, 61, 7, 1); ctx.fillRect(1, 55, 1, 7);
    ctx.fillRect(120, 61, 7, 1); ctx.fillRect(126, 55, 1, 7);
  }
}

function drawEyeStyleOverlay(ctx, eyeStyle, t, col){
  ctx.fillStyle = col;
  if (eyeStyle === 1) { // Sparkle
    if (Math.floor(t * 3.5) & 1) {
      ctx.fillRect(20, 11, 5, 1); ctx.fillRect(22, 9, 1, 5);
      ctx.fillRect(102, 11, 5, 1); ctx.fillRect(104, 9, 1, 5);
    }
  } else if (eyeStyle === 2) { // Cozy
    ctx.fillStyle = '#040a10';
    ctx.fillRect(16, 8, 40, 5); ctx.fillRect(72, 8, 40, 5);
    ctx.fillStyle = col;
    ctx.fillRect(20, 13, 32, 1); ctx.fillRect(76, 13, 32, 1);
  } else if (eyeStyle === 3) { // Cyber
    const sy = 15 + Math.floor((t * 22) % 22);
    ctx.fillStyle = '#040a10';
    ctx.fillRect(20, sy, 32, 1.5); ctx.fillRect(76, sy, 32, 1.5);
  } else if (eyeStyle === 4) { // Royal
    const sp = (Math.floor(t * 3) & 1) ? 3 : 2;
    ctx.fillRect(64 - sp, 10, sp * 2 + 1, 1);
    ctx.fillRect(64, 10 - sp, 1, sp * 2 + 1);
  }
}

function drawAccessoryOverlay(ctx, accId, t, col){
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.2;
  if (accId === 1) {
    drawWinterScarf(ctx, 64, 41, 46, 22, t, col);
  } else if (accId === 2) { // Beanie
    ctx.fillStyle = '#040a10'; ctx.fillRect(28, 0, 72, 10);
    ctx.fillStyle = col;
    ctx.fillRect(30, 8, 68, 2);
    for (let x = 34; x < 94; x += 6) ctx.fillRect(x, 6, 1, 3);
    ctx.beginPath(); ctx.moveTo(32,7); ctx.lineTo(46,2); ctx.lineTo(82,2); ctx.lineTo(96,7); ctx.stroke();
    fillCircle(ctx, 64, 2.5, 2.5, col);
  } else if (accId === 3) { // Shades
    ctx.fillStyle = '#040a10';
    ctx.fillRect(16, 17, 40, 15); ctx.fillRect(72, 17, 40, 15);
    ctx.strokeRect(16.5, 17.5, 39, 14); ctx.strokeRect(72.5, 17.5, 39, 14);
    ctx.fillStyle = col; ctx.fillRect(56, 22, 16, 2);
    ctx.beginPath(); ctx.moveTo(21,29); ctx.lineTo(29,20); ctx.moveTo(77,29); ctx.lineTo(85,20); ctx.stroke();
  } else if (accId === 4) { // DJ Phones
    ctx.beginPath(); ctx.moveTo(10,14); ctx.lineTo(20,2); ctx.lineTo(108,2); ctx.lineTo(118,14); ctx.stroke();
    ctx.fillRect(4, 15, 8, 26); ctx.fillRect(116, 15, 8, 26);
  } else if (accId === 5) { // Elite Crown
    const bob = Math.round(Math.sin(t * 4));
    ctx.fillStyle = '#040a10'; ctx.fillRect(48, 1 + bob, 32, 11);
    ctx.fillStyle = col;
    ctx.beginPath();
    ctx.moveTo(50,10+bob); ctx.lineTo(54,2+bob); ctx.lineTo(59,10+bob);
    ctx.lineTo(64,1+bob); ctx.lineTo(69,10+bob); ctx.lineTo(74,2+bob); ctx.lineTo(78,10+bob);
    ctx.closePath(); ctx.fill();
    ctx.fillRect(50, 9 + bob, 29, 2.5);
  }
}

// Faithful iconic DeskBuddy face (matches user's reference OLED eyes + eyes.h emotions!)
function drawDeskBuddyFace(ctx, emoId, eyeStyle, accId, thmId, evoStg, t, animate){
  clearOled(ctx);
  const col = getPxColor(thmId);
  drawThemeOverlay(ctx, thmId || 0, t, col);

  const bob = animate ? Math.sin(t * 2.4) * 1.1 : 0;
  const blinkPhase = animate ? (t % 3.8) : 0;
  const blinking = animate && blinkPhase > 3.64 && emoId !== 6 && emoId !== 2 && emoId !== 10;
  const gazeX = animate ? Math.sin(t * 0.9) * 2.4 : 0;

  const lx = 36, rx = 92, ey = 28 + bob;
  const outerR = (emoId === 6) ? 19 : 17;
  const pupilR = (emoId === 6) ? 9 : 11.5;

  function drawOneEye(cx, isRight){
    if (emoId === 2) { // Love hearts
      const s = 10 + (animate ? Math.sin(t * 6) * 1.2 : 0);
      fillCircle(ctx, cx - s * 0.45, ey - 3, s * 0.55, col);
      fillCircle(ctx, cx + s * 0.45, ey - 3, s * 0.55, col);
      ctx.beginPath(); ctx.moveTo(cx - s, ey - 1); ctx.lineTo(cx + s, ey - 1); ctx.lineTo(cx, ey + s); ctx.closePath(); ctx.fill();
      return;
    }
    if (emoId === 10 && isRight) { // Wink right eye
      ctx.strokeStyle = col; ctx.lineWidth = 3;
      ctx.beginPath(); ctx.arc(cx, ey + 3, 12, Math.PI * 1.15, Math.PI * 1.85); ctx.stroke();
      return;
    }
    if (blinking) {
      ctx.fillStyle = col;
      ctx.fillRect(cx - 15, ey, 30, 3);
      return;
    }
    // Iconic cyan outer ring + dark eccentric pupil + crisp upper-left glint!
    fillCircle(ctx, cx, ey, outerR, col);
    const px = cx - 2 + gazeX + (emoId === 8 ? 3 : 0) + (emoId === 9 ? Math.cos(t * 9) * 4 : 0);
    const py = ey - 1 + (emoId === 5 ? 3 : 0) + (emoId === 9 ? Math.sin(t * 9) * 4 : 0);
    fillCircle(ctx, px, py, pupilR, '#040a10');
    if (emoId === 11) { // Starry sparkle inside pupil
      ctx.fillStyle = col;
      ctx.fillRect(px - 4, py, 9, 1.5); ctx.fillRect(px, py - 4, 1.5, 9);
    } else {
      ctx.fillStyle = col;
      ctx.fillRect(px - 4, py - 5, 3, 3);
    }

    // Emotion lids & brows
    ctx.fillStyle = '#040a10';
    if (emoId === 1) { // Happy bottom crescent
      fillCircle(ctx, cx, ey + 15, 15, '#040a10');
    } else if (emoId === 3) { // Annoyed flat top lid
      ctx.fillRect(cx - 19, ey - 19, 38, 13);
      ctx.fillStyle = col; ctx.fillRect(cx - 17, ey - 6, 34, 2);
    } else if (emoId === 4) { // Angry diagonal brow
      ctx.beginPath();
      if (!isRight) { ctx.moveTo(cx - 20, ey - 19); ctx.lineTo(cx + 20, ey - 19); ctx.lineTo(cx + 20, ey - 2); ctx.lineTo(cx - 20, ey - 12); }
      else          { ctx.moveTo(cx - 20, ey - 19); ctx.lineTo(cx + 20, ey - 19); ctx.lineTo(cx + 20, ey - 12); ctx.lineTo(cx - 20, ey - 2); }
      ctx.closePath(); ctx.fill();
    } else if (emoId === 5) { // Sad droop + tear
      ctx.beginPath();
      if (!isRight) { ctx.moveTo(cx - 20, ey - 19); ctx.lineTo(cx + 20, ey - 19); ctx.lineTo(cx + 20, ey - 12); ctx.lineTo(cx - 20, ey - 3); }
      else          { ctx.moveTo(cx - 20, ey - 19); ctx.lineTo(cx + 20, ey - 19); ctx.lineTo(cx + 20, ey - 3); ctx.lineTo(cx - 20, ey - 12); }
      ctx.closePath(); ctx.fill();
      if (isRight) fillCircle(ctx, cx + 10, ey + 14 + (animate ? (t * 8) % 6 : 2), 2, col);
    } else if (emoId === 7) { // Sleepy heavy lids
      ctx.fillRect(cx - 19, ey - 19, 38, 16);
      ctx.fillStyle = col; ctx.fillRect(cx - 16, ey - 3, 32, 2);
    } else if (emoId === 8) { // Suspicious narrow slit
      ctx.fillRect(cx - 19, ey - 19, 38, 12);
      ctx.fillRect(cx - 19, ey + 8, 38, 12);
    } else if (emoId === 13) { // Shy blush
      ctx.fillStyle = col;
      for (let k = -5; k <= 5; k += 4) ctx.fillRect(cx + k, ey + 17, 2, 1.5);
    }
  }

  drawOneEye(lx, false);
  drawOneEye(rx, true);

  // Cute smile / mouth matching user reference image!
  ctx.strokeStyle = col; ctx.lineWidth = 2;
  ctx.beginPath();
  if (emoId === 4 || emoId === 5) {
    ctx.arc(64, 57 + bob, 7, Math.PI * 1.15, Math.PI * 1.85);
  } else if (emoId === 6) {
    ctx.arc(64, 53 + bob, 4, 0, Math.PI * 2);
  } else if (emoId === 3 || emoId === 8) {
    ctx.moveTo(56, 53 + bob); ctx.lineTo(72, 53 + bob);
  } else {
    ctx.arc(64, 48 + bob, 9, Math.PI * 0.18, Math.PI * 0.82);
  }
  ctx.stroke();

  if (emoId === 7) { // Sleepy zZ
    ctx.fillStyle = col; ctx.font = 'bold 9px monospace';
    ctx.fillText('zZ', 105, 14 - (animate ? Math.sin(t * 2) * 2 : 0));
  }
  if (emoId === 12) drawAccessoryOverlay(ctx, 3, t, col);

  drawEyeStyleOverlay(ctx, eyeStyle || 0, t, col);
  drawAccessoryOverlay(ctx, accId || 0, t, col);
}

// Authentic 128x64 Cute Scene Thumbnails (all 28 scenes!)
function drawCuteScene(ctx, id, t){
  clearOled(ctx);
  const col = '#35f3ff';
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.4;
  // Mini eyes top helper
  const miniEyes = (cy) => {
    fillCircle(ctx, 48, cy, 7, col); fillCircle(ctx, 48, cy, 4, '#040a10');
    fillCircle(ctx, 80, cy, 7, col); fillCircle(ctx, 80, cy, 4, '#040a10');
  };
  switch(id){
    case 1: miniEyes(20); ctx.strokeRect(32,36,64,22); ctx.beginPath(); ctx.moveTo(64,36); ctx.lineTo(64,58); ctx.stroke(); break; // Reading
    case 2: miniEyes(18); const y=44+Math.sin(t*5)*4; ctx.fillRect(34,y,60,3); ctx.fillRect(28,y-6,6,15); ctx.fillRect(94,y-6,6,15); break; // Workout
    case 3: miniEyes(20); ctx.strokeRect(48,36,28,20); ctx.beginPath(); ctx.arc(78,46,6,-1.4,1.4); ctx.stroke(); ctx.fillRect(56,28,2,5); ctx.fillRect(64,26,2,7); break; // Coffee
    case 4: miniEyes(22); fillCircle(ctx,20,30,4,col); ctx.fillRect(23,14,2,16); fillCircle(ctx,104,26,4,col); ctx.fillRect(107,10,2,16); break; // Music
    case 5: ctx.fillRect(38,28,18,2); ctx.fillRect(72,28,18,2); ctx.font='bold 10px monospace'; ctx.fillText('zZ',96,18); strokeCircle(ctx,20,16,7,col); break; // Night Sleep
    case 6: miniEyes(19); ctx.strokeRect(36,36,56,20); ctx.fillRect(46,44,10,3); ctx.fillRect(50,40,3,11); fillCircle(ctx,78,43,2.5,col); fillCircle(ctx,84,48,2.5,col); break; // Gamer
    case 7: ctx.strokeRect(8,6,112,52); ctx.font='9px monospace'; ctx.fillText('> 0110101',14,22); ctx.fillText('> READY_',14,38); ctx.fillText('> OK 60FPS',14,50); break; // Hacker
    case 8: miniEyes(24); ctx.strokeRect(44,6,40,10); ctx.beginPath(); ctx.moveTo(34,48); ctx.lineTo(86,48); ctx.stroke(); fillCircle(ctx,62,38+Math.sin(t*6)*4,5,col); break; // Chef
    case 9: miniEyes(18); ctx.beginPath(); ctx.moveTo(46,56); ctx.lineTo(82,56); ctx.lineTo(64,30); ctx.closePath(); ctx.stroke(); fillCircle(ctx,60,48,2,col); fillCircle(ctx,68,46,2,col); break; // Pizza
    case 10: miniEyes(24); for(let i=0;i<9;i++){const rx=12+i*13,ry=((t*40+i*17)%54); ctx.fillRect(rx,ry,1.5,7);} break; // Rainy
    case 11: fillCircle(ctx,108,14,8,col); drawDeskBuddyFace(ctx,12,0,3,0,0,t,false); break; // Sunny Cool
    case 12: ctx.beginPath(); ctx.moveTo(64,8); ctx.lineTo(76,34); ctx.lineTo(52,34); ctx.closePath(); ctx.stroke(); ctx.fillRect(56,34,16,14); ctx.beginPath(); ctx.moveTo(58,48); ctx.lineTo(64,60); ctx.lineTo(70,48); ctx.fill(); break; // Rocket
    case 13: ctx.beginPath(); ctx.moveTo(4,34); ctx.lineTo(36,34); ctx.lineTo(48,14); ctx.lineTo(60,52); ctx.lineTo(72,22); ctx.lineTo(84,34); ctx.lineTo(124,34); ctx.stroke(); break; // Heartbeat
    case 14: strokeCircle(ctx,64,32,12+Math.sin(t*2)*5,col); strokeCircle(ctx,64,32,24,col); break; // Meditate
    case 15: miniEyes(26); for(let i=0;i<14;i++){ctx.fillRect((i*23+11)%120,(i*17+6)%56,3,3);} break; // Party
    case 16: ctx.beginPath(); ctx.arc(64,28,18,Math.PI,0); ctx.lineTo(82,52); ctx.lineTo(73,46); ctx.lineTo(64,52); ctx.lineTo(55,46); ctx.lineTo(46,52); ctx.closePath(); ctx.stroke(); fillCircle(ctx,58,28,3,col); fillCircle(ctx,70,28,3,col); break; // Ghost
    case 17: ctx.strokeRect(24,18,74,28); ctx.fillRect(98,26,6,12); for(let i=0;i<5;i++) ctx.fillRect(30+i*13,23,9,18); break; // Power Charge
    case 18: drawDeskBuddyFace(ctx,1,0,4,0,0,t,false); break; // DJ Party
    case 19: strokeCircle(ctx,64,32,24,col); strokeCircle(ctx,64,32,15,col); fillCircle(ctx,64,32,5,col); ctx.beginPath(); ctx.moveTo(96,10); ctx.lineTo(82,36); ctx.stroke(); break; // Vinyl
    case 20: for(let i=0;i<12;i++){const h=12+Math.abs(Math.sin(t*4+i*0.6))*38; ctx.fillRect(10+i*9,58-h,6,h);} break; // EQ Wave
    case 21: for(let i=-3;i<=3;i++){ctx.beginPath(); ctx.moveTo(64,58); ctx.lineTo(64+i*22,4); ctx.stroke();} break; // Laser Pulse
    case 22: ctx.strokeRect(18,12,92,40); strokeCircle(ctx,44,32,10,col); strokeCircle(ctx,84,32,10,col); ctx.fillRect(44,28,40,8); break; // Cassette
    case 23: ctx.beginPath(); for(let x=4;x<124;x+=3){const y=32+Math.sin(x*0.14+t*4)*18; x===4?ctx.moveTo(x,y):ctx.lineTo(x,y);} ctx.stroke(); break; // Retro Scope
    case 24: ctx.strokeRect(50,12,28,20); fillCircle(ctx,58,22,2.5,col); fillCircle(ctx,70,22,2.5,col); ctx.strokeRect(54,32,20,16); ctx.beginPath(); ctx.moveTo(54,36); ctx.lineTo(40,26); ctx.moveTo(74,36); ctx.lineTo(88,26); ctx.stroke(); break; // Dancing Robot
    case 25: const hs=[26,42,30,50,22,38,44,28]; hs.forEach((h,i)=>{ctx.strokeRect(6+i*15,62-h,12,h);}); break; // Neon City
    case 26: for(let w=0;w<3;w++){ctx.beginPath(); for(let x=0;x<128;x+=4){const y=26+w*12+Math.sin(x*0.09+t*3+w)*5; x===0?ctx.moveTo(x,y):ctx.lineTo(x,y);} ctx.stroke();} break; // Ocean Wave
    case 27: for(let i=0;i<4;i++){ctx.beginPath(); ctx.moveTo(20+i*26,12+i*8); ctx.lineTo(4+i*26,24+i*8); ctx.stroke(); fillCircle(ctx,20+i*26,12+i*8,2,col);} break; // Shooting Stars
    default: ctx.strokeRect(10,8,108,48); ctx.fillRect(22,22,8,20); ctx.fillRect(98,18,8,20); fillCircle(ctx,64,32,3.5,col); break; // Retro Game
  }
}

// Authentic 128x64 Animal Scenes using REAL PROGMEM sprites from AnimalSprites.h!
function drawAnimalScene(ctx, id, t){
  clearOled(ctx);
  const col = '#9beeff';
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.2;
  const f = (Math.floor(t * 3) & 1) === 0;
  if (id === 0) { // Signature Penguin Winter Scene (Scarf + Playing Penguins + Snowflakes!)
    drawDeskBuddyFace(ctx, 0, 0, 1, 1, 0, t, false);
    ctx.fillStyle = col; ctx.fillRect(0, 58, 128, 1);
    drawSprite(ctx, 'SPR_SNOWFLAKE', 10, 8, false, col);
    drawSprite(ctx, 'SPR_SNOWFLAKE', 110, 10, false, col);
    drawSprite(ctx, f ? 'SPR_PENGUIN_WAVE' : 'SPR_PENGUIN_WALK_A', 8, 43, false, col);
    drawSprite(ctx, 'SPR_PENGUIN_SLIDE', 102, 47, true, col);
  } else if (id === 1) { // Penguin Parade
    ctx.fillRect(0, 54, 128, 1);
    drawSprite(ctx, f ? 'SPR_PENGUIN_WALK_A' : 'SPR_PENGUIN_WALK_B', 14, 39, false, col);
    drawSprite(ctx, f ? 'SPR_PENGUIN_WALK_B' : 'SPR_PENGUIN_WALK_A', 40, 39, false, col);
    drawSprite(ctx, 'SPR_PENGUIN_SLIP', 68, 41, false, col);
    drawSprite(ctx, 'SPR_PENGUIN_WAVE', 98, 39, false, col);
  } else if (id === 2) { // Penguin Dance
    ctx.fillRect(0, 54, 128, 1);
    drawSprite(ctx, f ? 'SPR_PENGUIN_WAVE' : 'SPR_PENGUIN_WALK_A', 30, 36, false, col);
    drawSprite(ctx, f ? 'SPR_PENGUIN_WALK_B' : 'SPR_PENGUIN_WAVE', 84, 36, true, col);
    ctx.font = 'bold 10px monospace'; ctx.fillText('\u266A  \u266B', 50, 18);
  } else if (id === 3) { // Sleepy Penguin
    strokeCircle(ctx, 104, 14, 7, col);
    ctx.fillRect(10, 52, 108, 1);
    drawSprite(ctx, 'SPR_PENGUIN_SLEEP', 56, 41, false, col);
    ctx.font = 'bold 9px monospace'; ctx.fillText('zZ', 74, 34);
  } else if (id === 4) { // Curious Cat
    ctx.fillRect(0, 54, 128, 1);
    drawSprite(ctx, f ? 'SPR_CAT_A' : 'SPR_CAT_B', 44, 41, false, '#35f3ff');
    strokeCircle(ctx, 82, 49, 4.5, '#35f3ff');
  } else if (id === 5) { // Happy Puppy
    ctx.fillRect(0, 54, 128, 1);
    drawSprite(ctx, f ? 'SPR_DOG_A' : 'SPR_DOG_B', 54, 40, false, '#35f3ff');
    ctx.font = 'bold 9px monospace'; ctx.fillText('WOOF!', 76, 30);
  } else if (id === 6) { // Bunny Meadow
    ctx.beginPath(); ctx.arc(32, 68, 36, Math.PI, 0); ctx.arc(96, 68, 36, Math.PI, 0); ctx.stroke();
    drawSprite(ctx, f ? 'SPR_RABBIT_SIT' : 'SPR_RABBIT_HOP', 58, 34, false, '#4df2b2');
  } else { // Forest Friends (Owl + Fox + Duck + Bear!)
    ctx.fillRect(0, 56, 128, 1);
    drawSprite(ctx, f ? 'SPR_OWL_OPEN' : 'SPR_OWL_BLINK', 12, 12, false, '#4df2b2');
    drawSprite(ctx, f ? 'SPR_FOX_A' : 'SPR_FOX_B', 38, 43, false, '#4df2b2');
    drawSprite(ctx, f ? 'SPR_DUCK_A' : 'SPR_DUCK_B', 72, 44, false, '#4df2b2');
    drawSprite(ctx, f ? 'SPR_BEAR_A' : 'SPR_BEAR_WAVE', 98, 42, false, '#4df2b2');
  }
}

// Authentic 128x64 Game / Boss / Cup / World Thumbnails
function drawGameThumb(ctx, kind, id, t){
  clearOled(ctx);
  const col = (kind === 'boss') ? '#ff7c98' : (kind === '2p' ? '#4df2b2' : (kind === 'cup' ? '#ffbe55' : '#35f3ff'));
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.4;
  if (kind === '1p') {
    switch(id){
      case 0: ctx.fillRect(68,0,14,20); ctx.fillRect(68,42,14,22); ctx.fillRect(102,0,14,28); ctx.fillRect(102,48,14,16); fillCircle(ctx,32,30,5,col); break; // Flappy
      case 1: ctx.fillRect(0,52,128,2); ctx.fillRect(22,34,12,18); ctx.fillRect(74,38,6,14); ctx.fillRect(98,42,5,10); break; // Dino
      case 2: ctx.fillRect(6,18,4,22); ctx.fillRect(118,24,4,22); fillCircle(ctx,64,32,3.5,col); for(let y=4;y<60;y+=8) ctx.fillRect(63,y,2,4); break; // Pong
      case 3: ctx.strokeRect(4,4,120,56); for(let i=0;i<6;i++) ctx.fillRect(30+i*7,30,6,6); ctx.fillRect(65,23,6,7); fillCircle(ctx,96,24,3,col); break; // Snake
      case 4: for(let r=0;r<3;r++) for(let c=0;c<7;c++) ctx.fillRect(10+c*16,8+r*7,13,4); ctx.fillRect(48,54,32,4); fillCircle(ctx,64,42,3,col); break; // Breakout
      case 5: ctx.beginPath(); ctx.moveTo(64,42); ctx.lineTo(54,56); ctx.lineTo(74,56); ctx.closePath(); ctx.fill(); ctx.fillRect(63,24,2,14); ctx.strokeRect(24,10,14,9); ctx.strokeRect(56,10,14,9); ctx.strokeRect(88,10,14,9); break; // Space
      case 6: ctx.beginPath(); ctx.moveTo(64,46); ctx.lineTo(56,58); ctx.lineTo(72,58); ctx.closePath(); ctx.stroke(); strokeCircle(ctx,30,18,6,col); strokeCircle(ctx,84,26,8,col); strokeCircle(ctx,108,14,5,col); break; // Meteor
      case 7: ctx.strokeRect(14,12,100,40); ctx.font='bold 18px monospace'; ctx.fillText('NOW!',42,39); break; // Reaction
      case 8: strokeCircle(ctx,64,32,22,col); strokeCircle(ctx,64,32,12,col); fillCircle(ctx,64,32,4,col); break; // DJ Beat
      case 9: ctx.strokeRect(8,8,112,48); ctx.beginPath(); ctx.moveTo(64,8); ctx.lineTo(64,56); ctx.stroke(); ctx.fillRect(14,22,3,18); ctx.fillRect(111,26,3,18); fillCircle(ctx,56,28,3.5,col); break; // Tennis 1P
      default: ctx.strokeRect(14,14,42,36); ctx.fillRect(72,14,42,36); ctx.fillStyle='#040a10'; ctx.font='bold 12px monospace'; ctx.fillText('R',89,36); ctx.fillStyle=col; ctx.fillText('L',31,36); break; // Memory
    }
  } else if (kind === '2p') {
    ctx.font = 'bold 9px monospace'; ctx.fillText('P1', 6, 11); ctx.fillText('P2', 110, 11);
    switch(id){
      case 0: ctx.fillRect(63,14,2,46); ctx.font='bold 14px monospace'; ctx.fillText('DRAW!',42,40); break;
      case 1: ctx.fillRect(12,34,104,4); ctx.fillRect(64,22,3,26); fillCircle(ctx,56,36,5,col); break;
      case 2: strokeCircle(ctx,34,36,14,col); strokeCircle(ctx,94,36,14,col); fillCircle(ctx,34,36,4,col); fillCircle(ctx,94,36,4,col); break;
      case 3: strokeCircle(ctx,36,36,15,col); strokeCircle(ctx,92,36,15,col); ctx.fillRect(58,20,12,32); break;
      case 4: ctx.fillRect(8,18,4,24); ctx.fillRect(116,24,4,24); fillCircle(ctx,64,34,3.5,col); break;
      case 5: ctx.strokeRect(6,14,116,44); strokeCircle(ctx,64,36,10,col); fillCircle(ctx,24,36,5,col); fillCircle(ctx,104,36,5,col); break;
      case 6: ctx.fillRect(63,34,2,26); fillCircle(ctx,26,52,6,col); fillCircle(ctx,102,52,6,col); fillCircle(ctx,64,20,4,col); break;
      default: ctx.strokeRect(8,14,112,44); ctx.fillRect(63,14,2,44); ctx.fillRect(14,26,4,18); ctx.fillRect(110,30,4,18); fillCircle(ctx,54,32,3.5,col); break;
    }
  } else if (kind === 'boss') {
    if (id === 0) { // Glitch Bug
      ctx.strokeRect(42,14,44,28); ctx.fillRect(52,22,7,7); ctx.fillRect(69,22,7,7);
      ctx.beginPath(); ctx.moveTo(42,14); ctx.lineTo(34,6); ctx.moveTo(86,14); ctx.lineTo(94,6); ctx.stroke();
      ctx.fillRect(30,24,10,3); ctx.fillRect(88,24,10,3);
    } else if (id === 1) { // Frost Golem
      ctx.beginPath(); ctx.moveTo(64,6); ctx.lineTo(90,22); ctx.lineTo(84,48); ctx.lineTo(44,48); ctx.lineTo(38,22); ctx.closePath(); ctx.stroke();
      ctx.fillRect(52,24,7,5); ctx.fillRect(69,24,7,5);
      drawSprite(ctx, 'SPR_SNOWFLAKE', 14, 14, false, '#9beeff');
      drawSprite(ctx, 'SPR_SNOWFLAKE', 106, 14, false, '#9beeff');
    } else { // Mega DJ Bot
      strokeCircle(ctx, 26, 34, 14, col); strokeCircle(ctx, 102, 34, 14, col);
      ctx.strokeRect(44, 14, 40, 34); ctx.fillRect(52, 24, 24, 6);
    }
    ctx.fillRect(24, 55, 80, 4);
  } else if (kind === 'cup') {
    // Trophy Cup
    ctx.beginPath(); ctx.moveTo(44,12); ctx.lineTo(84,12); ctx.lineTo(76,34); ctx.lineTo(52,34); ctx.closePath(); ctx.stroke();
    ctx.fillRect(60,34,8,12); ctx.fillRect(48,46,32,5);
    ctx.font='bold 10px monospace';
    ctx.fillText(id===1?'3R':(id===2?'5R':(id===3?'2P':'BR')), 57, 27);
  } else if (kind === 'mod') {
    ctx.strokeRect(14,10,100,44);
    ctx.font='bold 13px monospace';
    const lbl = ['1.0x','1.38x','REV','1-HP','RND','SURV','BOSS'][id] || 'MOD';
    ctx.fillText(lbl, 44, 37);
  } else if (kind === 'world') {
    if (id === 0) { drawAnimalScene(ctx, 6, t); drawSprite(ctx, 'SPR_CAT_A', 18, 40, false, '#4df2b2'); }
    else if (id === 1) { drawAnimalScene(ctx, 0, t); }
    else if (id === 2) { drawAnimalScene(ctx, 7, t); }
    else if (id === 3) { drawCuteScene(ctx, 20, t); drawSprite(ctx, 'SPR_PENGUIN_WAVE', 58, 12, false, '#35f3ff'); }
    else { drawCuteScene(ctx, 27, t); drawAccessoryOverlay(ctx, 5, t, '#ffbe55'); }
  }
}

// ===== HERO LIVE CHARACTER CANVAS =====
let heroLastFrame = 0;
function renderHeroCanvas(ts){
  requestAnimationFrame(renderHeroCanvas);
  if (ts - heroLastFrame < 50) return; // Lean ~20 FPS client render
  heroLastFrame = ts;
  const cv = $('heroCanvas');
  if (!cv) return;
  const ctx = cv.getContext('2d');
  const t = ts * 0.001;

  const st = S.status || {};
  const cu = S.custom || {};
  const p = S.preview;

  let thm = (p && p.thm !== undefined) ? p.thm : (cu.thm ?? st.thm ?? 0);
  let acc = (p && p.acc !== undefined) ? p.acc : (cu.acc ?? st.acc ?? 0);
  let eye = (p && p.eye !== undefined) ? p.eye : (cu.eye ?? st.eye ?? 0);
  let evoStg = st.evoStg ?? 0;

  if (p && p.kind === 'scene') {
    drawCuteScene(ctx, p.scene, t);
  } else if (p && p.kind === 'ani') {
    drawAnimalScene(ctx, p.ani, t);
  } else if (p && p.kind === 'emo') {
    drawDeskBuddyFace(ctx, p.emo, eye, acc, thm, evoStg, t, true);
  } else if (p && p.kind === 'cust') {
    drawDeskBuddyFace(ctx, st.emo ?? 0, eye, acc, thm, evoStg, t, true);
  } else {
    // Live device mirror
    const mk = st.mainKind ?? 0;
    if (mk === 1 && st.scene > 0) drawCuteScene(ctx, st.scene, t);
    else if (mk === 2) drawAnimalScene(ctx, st.ani ?? 0, t);
    else drawDeskBuddyFace(ctx, st.emo ?? 0, eye, acc, thm, evoStg, t, true);
  }

  // Modal canvas if open
  if (S.modal) {
    const mc = $('gmCanvas');
    if (mc) drawGameThumb(mc.getContext('2d'), S.modal.kind, S.modal.id, t);
  }
}

// ===== PREVIEW vs APPLY ENGINE =====
window.setPreview = function(obj){
  S.preview = obj;
  updatePreviewBanner();
  renderStudio();
  $('sec-character').scrollIntoView({behavior:'smooth', block:'nearest'});
};

window.clearPreview = function(){
  S.preview = null;
  updatePreviewBanner();
  renderStudio();
};

function updatePreviewBanner(){
  const ban = $('previewBanner');
  const tag = $('liveModeTag');
  const sync = $('studioSyncBadge');
  if (!S.preview) {
    ban.classList.add('hidden');
    tag.textContent = S.online ? 'LIVE DEVICE' : 'OFFLINE';
    tag.className = 'badge ' + (S.online ? 'mint' : 'coral');
    if (sync) { sync.textContent = 'Synced'; sync.className = 'badge mint'; }
    return;
  }
  ban.classList.remove('hidden');
  $('previewMsg').textContent = 'Previewing: ' + S.preview.label + ' (not applied to DeskBuddy yet)';
  const btn = $('btnApplyPreview');
  btn.disabled = !!S.preview.locked;
  btn.textContent = S.preview.locked ? ('Locked (' + S.preview.req + ')') : 'Apply to DeskBuddy';
  tag.textContent = 'LOCAL PREVIEW';
  tag.className = 'badge amber';
  if (sync) { sync.textContent = 'Preview Active'; sync.className = 'badge amber'; }
}

window.applyPreview = async function(){
  if (!S.preview || S.preview.locked) return;
  const p = S.preview;
  let url = '';
  if (p.kind === 'emo') url = '/api/emo?e=' + p.emo;
  else if (p.kind === 'scene') url = '/api/scene?s=' + p.scene;
  else if (p.kind === 'ani') url = '/api/animal?i=' + p.ani;
  else if (p.kind === 'cust') url = p.url;
  if (!url) return;
  const ok = await cmd(url);
  if (ok) { S.preview = null; updatePreviewBanner(); }
};

// ===== COMMAND SENDER (DEVICE-FIRST HTTP 409 SAFE!) =====
window.cmd = async function(url){
  try {
    const r = await fetch(url);
    const txt = await r.text();
    if (r.status === 409) {
      toast('Device Priority Active: ' + txt, 'conflict');
      return false;
    }
    if (!r.ok) {
      toast('Rejected (' + r.status + '): ' + txt, 'err');
      return false;
    }
    toast('Confirmed by DeskBuddy: ' + txt, 'ok');
    await seqRefresh(true);
    return true;
  } catch (e) {
    toast('DeskBuddy unreachable — check Wi-Fi connection', 'err');
    return false;
  }
};

// ===== 3. ANIMATIONS & EXPRESSIONS GALLERY =====
const ANIM_CATS = ['All','Idle','Happy','Sad','Angry','Sleepy','Reactions','Special','Animals','Secret','Evolution'];
function buildAllAnims(){
  return [
    ...EMOS.map(e => ({kind:'emo', id:e.id, n:e.n, cat:e.cat, d:e.d, url:'/api/emo?e='+e.id})),
    ...ANIS.map(a => ({kind:'ani', id:a.id, n:a.n, cat:a.cat, d:a.d, url:'/api/animal?i='+a.id})),
    ...SCENES.map(s => ({kind:'scene', id:s.id, n:s.n, cat:s.cat, d:s.d, url:'/api/scene?s='+s.id}))
  ];
}
const ALL_ANIMS = buildAllAnims();

function renderAnimTabs(){
  const el = $('animTabs');
  el.innerHTML = ANIM_CATS.map(c =>
    `<button class="tab${S.animCat===c?' act':''}" onclick="setAnimCat('${c}')">${c}</button>`
  ).join('');
}
window.setAnimCat = function(c){ S.animCat = c; renderAnimTabs(); renderAnimGallery(); };

function renderAnimGallery(){
  const list = S.animCat === 'All' ? ALL_ANIMS : ALL_ANIMS.filter(x => x.cat === S.animCat);
  $('animCount').textContent = list.length + ' Visuals';
  const grid = $('animGrid');
  grid.innerHTML = '';
  const st = S.status || {};
  list.forEach(item => {
    const isAct = (item.kind==='emo' && st.mainKind===0 && st.emo===item.id) ||
                  (item.kind==='scene' && st.mainKind===1 && st.scene===item.id) ||
                  (item.kind==='ani' && st.mainKind===2 && st.ani===item.id);
    const card = document.createElement('div');
    card.className = 'card' + (isAct ? ' active-card' : '');
    card.innerHTML =
      `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${item.cat}</span>${isAct?'<span class="thumb-tag r mint">LIVE</span>':''}</div>`+
      `<h4 class="c-title">${item.n}</h4>`+
      `<p class="c-desc">${item.d}</p>`+
      `<div class="c-foot">`+
        `<button class="btn-sm" data-p="1">Preview</button>`+
        `<button class="btn-pri btn-sm" data-go="1">Play</button>`+
      `</div>`;
    const ctx = card.querySelector('canvas').getContext('2d');
    if (item.kind === 'emo') drawDeskBuddyFace(ctx, item.id, 0, 0, 0, 0, 0.5, false);
    else if (item.kind === 'ani') drawAnimalScene(ctx, item.id, 0.5);
    else drawCuteScene(ctx, item.id, 0.5);

    card.querySelector('[data-p]').onclick = () => setPreview({
      kind: item.kind, [item.kind]: item.id, label: item.n
    });
    card.querySelector('[data-go]').onclick = () => cmd(item.url);
    grid.appendChild(card);
  });
}

// ===== 4. VISUAL ARCADE CENTER =====
window.setArcadeTab = function(t){
  S.arcadeTab = t;
  document.querySelectorAll('#arcadeTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.atab === t));
  renderArcade();
};

function compatLabels(mask){
  const out = [];
  MODS.forEach(m => { if (m.id > 0 && (mask & (1 << m.id))) out.push(m.n); });
  return out.length ? out.join(', ') : 'Classic Only';
}

function openGameModal(obj){
  S.modal = obj;
  $('gmTitle').textContent = obj.n;
  $('gmDesc').textContent = obj.d;
  $('gmBadges').innerHTML = (obj.badges || []).map(b => `<span class="badge ${b[1]||''}">${b[0]}</span>`).join('');
  $('gmMeta').innerHTML = (obj.stats || []).map(s => `<div class="stat-tile"><div class="stat-n">${s[1]}</div><div class="stat-l">${s[0]}</div></div>`).join('');
  $('gmCompat').textContent = obj.compat || '';
  const btn = $('gmLaunchBtn');
  btn.disabled = !!obj.locked;
  btn.textContent = obj.locked ? ('Locked: ' + obj.req) : (obj.cta || 'Launch on DeskBuddy');
  btn.onclick = async () => { const ok = await cmd(obj.url); if (ok) closeModal(); };
  $('gameModal').classList.remove('hidden');
}
window.closeModal = function(){ S.modal = null; $('gameModal').classList.add('hidden'); };

function renderArcade(){
  const grid = $('arcadeGrid');
  grid.innerHTML = '';
  const a = S.arcade || {};
  const b = S.boss || {};
  const hs = a.hs || [];
  const mhs = a.mhs || [];

  if (S.arcadeTab === '1p') {
    G1P.forEach(g => {
      const best = hs[g.id];
      const bestTxt = (best === undefined || best === 0 || (g.isMs && best >= 9999)) ? '--' : (g.isMs ? best + 'ms' : String(best));
      const mBest = mhs[g.id] || 0;
      const card = document.createElement('div');
      card.className = 'card';
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">1P SOLO</span><span class="thumb-tag r mint">BEST ${bestTxt}</span></div>`+
        `<h4 class="c-title">${g.n}<span class="badge">${g.diff}</span></h4>`+
        `<p class="c-desc">${g.d}</p>`+
        `<div class="c-foot"><button class="btn-sm" data-info="1">Details</button><button class="btn-pri btn-sm" data-go="1">Play 1P</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), '1p', g.id, 0.5);
      card.querySelector('[data-info]').onclick = () => openGameModal({
        kind:'1p', id:g.id, n:g.n, d:g.d, url:'/api/game?m=1p&i='+g.id,
        badges:[['1P Solo',''],['Difficulty: '+g.diff,'vio'],['Cup Eligible','mint']],
        stats:[['Normal Best',bestTxt],['Mod Best',mBest||'--'],['Controls',g.ctrl]],
        compat:'Compatible Modifiers: ' + compatLabels(g.modMask)
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/game?m=1p&i=' + g.id);
      grid.appendChild(card);
    });
  } else if (S.arcadeTab === '2p') {
    G2P.forEach(g => {
      const card = document.createElement('div');
      card.className = 'card';
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag mint">2P VERSUS</span><span class="thumb-tag r">${g.diff}</span></div>`+
        `<h4 class="c-title">${g.n}</h4>`+
        `<p class="c-desc">${g.d} (${g.ctrl})</p>`+
        `<div class="c-foot"><button class="btn-sm" data-info="1">Details</button><button class="btn-mint btn-sm" data-go="1">Play 2P</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), '2p', g.id, 0.5);
      card.querySelector('[data-info]').onclick = () => openGameModal({
        kind:'2p', id:g.id, n:g.n, d:g.d, url:'/api/game?m=2p&i='+g.id,
        badges:[['2P Local Versus','mint'],['P1=Touch G4 · P2=Btn G5','']],
        stats:[['Category',g.diff],['Exit','Hold 800ms']],
        compat:'2P Versus Cup compatible. Physical GPIO4 & GPIO5 controls required.'
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/game?m=2p&i=' + g.id);
      grid.appendChild(card);
    });
  } else if (S.arcadeTab === 'boss') {
    const liveBosses = b.bosses || [];
    BOSS_META.forEach((bm, i) => {
      const lb = liveBosses[i] || {u: i === 0, c: false, hp: bm.hp, t: 0};
      const card = document.createElement('div');
      card.className = 'card' + (lb.c ? ' active-card' : (!lb.u ? ' locked-card' : ''));
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag coral">HP ${lb.hp||bm.hp}</span><span class="thumb-tag r ${lb.c?'mint':(lb.u?'amber':'coral')}">${lb.c?'CLEARED':(lb.u?'READY':'LOCKED')}</span></div>`+
        `<h4 class="c-title">${bm.n}<span class="badge coral">+${bm.xp} XP</span></h4>`+
        `<p class="c-desc">${bm.d}</p>`+
        `<div class="c-foot"><button class="btn-sm" data-info="1">Details</button><button class="btn-coral btn-sm" data-go="1" ${!lb.u?'disabled':''}>${lb.u?'Fight Boss':'Locked'}</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), 'boss', i, 0.5);
      card.querySelector('[data-info]').onclick = () => openGameModal({
        kind:'boss', id:i, n:bm.n+' — '+bm.tag, d:bm.d, url:'/api/boss/start?i='+i,
        locked:!lb.u, req:bm.req, cta:'Enter Boss Arena',
        badges:[['HP '+(lb.hp||bm.hp),'coral'],[lb.c?'Defeated':'Undefeated',lb.c?'mint':'amber']],
        stats:[['First Clear','+'+bm.xp+' XP'],['Best Time',lb.t?(lb.t+'s'):'--'],['Controls','G4 Strike / G5 Parry']],
        compat:'Unlock Requirement: ' + bm.req
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/boss/start?i=' + i);
      grid.appendChild(card);
    });
  } else if (S.arcadeTab === 'cup') {
    CUPS.forEach(c => {
      const rec = c.id===1 ? (a.b3||0)+' pts' : (c.id===2 ? (a.b5||0)+' pts' : (c.id===3 ? ((a.p1||0)+'-'+(a.p2||0)) : ((a.brSec||0)?a.brSec+'s':'--')));
      const card = document.createElement('div');
      card.className = 'card';
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag amber">${c.tag}</span><span class="thumb-tag r mint">REC ${rec}</span></div>`+
        `<h4 class="c-title">${c.n}</h4>`+
        `<p class="c-desc">${c.d}</p>`+
        `<div class="c-foot"><button class="btn-pri btn-sm" data-go="1">Start Tournament</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), 'cup', c.id, 0.5);
      card.querySelector('[data-go]').onclick = () => cmd(c.url);
      grid.appendChild(card);
    });
  } else {
    const curMod = a.mod ?? 0;
    const clrMask = a.modMask ?? 0;
    MODS.forEach(m => {
      const isAct = curMod === m.id;
      const isClr = (clrMask & (1 << m.id)) !== 0;
      const card = document.createElement('div');
      card.className = 'card' + (isAct ? ' active-card' : '');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${m.pct} PTS</span>${isClr?'<span class="thumb-tag r mint">CLEARED</span>':''}</div>`+
        `<h4 class="c-title">${m.n}</h4>`+
        `<p class="c-desc">${m.d}</p>`+
        `<div class="c-foot"><button class="${isAct?'btn-mint':'btn-pri'} btn-sm" data-go="1">${isAct?'Active':'Select Modifier'}</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), 'mod', m.id, 0.5);
      card.querySelector('[data-go]').onclick = () => cmd('/api/arcade/mod?m=' + m.id);
      grid.appendChild(card);
    });
  }
}

// ===== 5. THEMES & CUSTOMIZATION STUDIO =====
window.setStudioTab = function(t){
  S.studioTab = t;
  document.querySelectorAll('#studioTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.stab === t));
  renderStudio();
};

function renderStudio(){
  const box = $('studioContent');
  const c = S.custom || {thm:0,acc:0,eye:0,thmMask:7,accMask:15,eyeMask:7,ani:true,sec:true,cat:0,frq:1};
  const st = S.status || {};
  box.innerHTML = '';

  if (S.studioTab === 'thm' || S.studioTab === 'acc' || S.studioTab === 'eye') {
    const grid = document.createElement('div');
    grid.className = 'grid-studio';
    const items = S.studioTab === 'thm' ? THMS : (S.studioTab === 'acc' ? ACCS : EYES);
    const mask = S.studioTab === 'thm' ? (c.thmMask ?? 7) : (S.studioTab === 'acc' ? (c.accMask ?? 15) : (c.eyeMask ?? 7));
    const activeId = S.studioTab === 'thm' ? (c.thm ?? 0) : (S.studioTab === 'acc' ? (c.acc ?? 0) : (c.eye ?? 0));
    const param = S.studioTab;

    items.forEach(item => {
      const unl = (mask & (1 << item.id)) !== 0;
      const isAct = activeId === item.id;
      const isPrev = S.preview && S.preview.kind === 'cust' && S.preview[param] === item.id;
      const card = document.createElement('div');
      card.className = 'card' + (isPrev ? ' preview-card' : (isAct ? ' active-card' : '')) + (!unl ? ' locked-card' : '');
      const sw = item.pal ? `<div class="swatch-row">${item.pal.map(h=>`<span class="swatch" style="background:${h}"></span>`).join('')}</div>` : '';
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag ${unl?'mint':'coral'}">${isAct?'EQUIPPED':(unl?item.req:'LOCKED '+item.req)}</span></div>`+
        `<h4 class="c-title">${item.n}</h4>${sw}<p class="c-desc">${item.d}</p>`+
        `<div class="c-foot">`+
          `<button class="btn-sm" data-p="1">Preview</button>`+
          `<button class="btn-pri btn-sm" data-go="1" ${!unl?'disabled':''}>${isAct?'Applied':'Apply'}</button>`+
        `</div>`;
      const ctx = card.querySelector('canvas').getContext('2d');
      const pThm = param === 'thm' ? item.id : (c.thm ?? 0);
      const pAcc = param === 'acc' ? item.id : (c.acc ?? 0);
      const pEye = param === 'eye' ? item.id : (c.eye ?? 0);
      drawDeskBuddyFace(ctx, st.emo ?? 0, pEye, pAcc, pThm, st.evoStg ?? 0, 0.5, false);

      card.querySelector('[data-p]').onclick = () => setPreview({
        kind:'cust', thm:pThm, acc:pAcc, eye:pEye, locked:!unl, req:item.req,
        label: item.n, url: '/api/custom/set?' + param + '=' + item.id
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/custom/set?' + param + '=' + item.id);
      grid.appendChild(card);
    });
    box.appendChild(grid);
  } else if (S.studioTab === 'ani') {
    const grid = document.createElement('div');
    grid.className = 'grid-studio';
    ANIS.forEach(a => {
      const card = document.createElement('div');
      card.className = 'card';
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">PROGMEM</span></div>`+
        `<h4 class="c-title">${a.n}</h4><p class="c-desc">${a.d}</p>`+
        `<div class="c-foot"><button class="btn-sm" data-p="1">Preview</button><button class="btn-mint btn-sm" data-go="1">Play</button></div>`;
      drawAnimalScene(card.querySelector('canvas').getContext('2d'), a.id, 0.5);
      card.querySelector('[data-p]').onclick = () => setPreview({kind:'ani', ani:a.id, label:a.n});
      card.querySelector('[data-go]').onclick = () => cmd('/api/animal?i=' + a.id);
      grid.appendChild(card);
    });
    box.appendChild(grid);
  } else {
    // Idle & Secret settings
    box.innerHTML = `
      <div class="cols2">
        <div class="panel">
          <h3>Idle Animation Mix &amp; Frequency</h3>
          <div class="meta-k" style="margin-bottom:6px">Idle Category (Current: ${c.catName||'All Mix'})</div>
          <div class="actions-row" style="margin-bottom:10px">
            ${['All Mix','Classic','Animals','Winter'].map((n,i)=>`<button class="${c.cat===i?'btn-pri':''} btn-sm" onclick="cmd('/api/custom/set?cat=${i}')">${n}</button>`).join('')}
          </div>
          <div class="meta-k" style="margin-bottom:6px">Animation Frequency (Current: ${c.frqName||'Normal'})</div>
          <div class="actions-row">
            ${['Low','Normal','High'].map((n,i)=>`<button class="${c.frq===i?'btn-pri':''} btn-sm" onclick="cmd('/api/custom/set?frq=${i}')">${n}</button>`).join('')}
          </div>
        </div>
        <div class="panel">
          <h3>Home Cameos &amp; Secret Events</h3>
          <p class="sec-sub" style="margin-bottom:10px">Active Secret Overlay: <b>${c.activeSec||'None'}</b></p>
          <div class="actions-row">
            <button class="${c.ani?'btn-mint':''}" onclick="cmd('/api/custom/set?ani=${c.ani?0:1}')">Animal Cameos: ${c.ani?'ON':'OFF'}</button>
            <button class="${c.sec?'btn-mint':''}" onclick="cmd('/api/custom/set?sec=${c.sec?0:1}')">Secret Events: ${c.sec?'ON':'OFF'}</button>
            <button onclick="cmd('/api/mode?m=cust')">Open OLED Customize</button>
          </div>
        </div>
      </div>`;
  }
}

// ===== 6. PERSONALITY, LIVING WORLD, PROGRESSION & DJ =====
function renderPersonalityAndWorld(){
  const st = S.status || {};
  const w = S.world || {};
  const curP = st.pers ?? 0;
  $('persActiveBadge').textContent = st.persName || 'Playful';
  const pc = $('persCards');
  pc.innerHTML = '';
  PERS.forEach(p => {
    const act = p.id === curP;
    const card = document.createElement('div');
    card.className = 'card' + (act ? ' active-card' : '');
    card.style.cursor = 'pointer';
    card.innerHTML =
      `<div class="thumb"><canvas width="128" height="64"></canvas>${act?'<span class="thumb-tag r mint">ACTIVE</span>':''}</div>`+
      `<h4 class="c-title">${p.n}</h4><p class="c-desc">${p.d}</p>`;
    drawDeskBuddyFace(card.querySelector('canvas').getContext('2d'), p.emo, 0, 0, 0, 0, 0.5, false);
    card.onclick = () => cmd('/api/personality?p=' + p.id);
    pc.appendChild(card);
  });

  $('traitBadge').textContent = w.trait || 'Balanced';
  $('worldSecBadge').textContent = (w.sec || 0) + '/' + (w.tot || 5) + ' Secrets';
  $('memStats').innerHTML = [
    ['Games Played', w.gSes ?? '--'],
    ['Focus Sessions', w.fSes ?? '--'],
    ['Cuddles', w.cSes ?? '--'],
    ['Win Streak', w.wStrk ?? '--'],
    ['World Visits', w.visits ?? '--'],
    ['Rare Reactions', w.rare ?? '--']
  ].map(x => `<div class="stat-tile"><div class="stat-n">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
  $('memRecent').textContent = 'Real NVS Memory · Weather: ' + (w.weather||'Calm') +
    ' · Last Game: ' + (w.lastGame||'None') + ' · Last Boss: ' + (w.lastBoss||'None') +
    ' · Returns: ' + (w.ret ?? 0);

  const wg = $('worldGrid');
  wg.innerHTML = '';
  WORLDS.forEach(area => {
    const unl = ((w.unlMask ?? 1) & (1 << area.id)) !== 0;
    const sec = ((w.secMask ?? 0) & (1 << area.id)) !== 0;
    const isCur = w.area === area.id;
    const card = document.createElement('div');
    card.className = 'card' + (isCur ? ' active-card' : '') + (!unl ? ' locked-card' : '');
    card.innerHTML =
      `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag ${unl?'mint':'coral'}">${unl?(isCur?'HERE':'OPEN'):'LOCKED'}</span>${sec?'<span class="thumb-tag r amber">SECRET FOUND</span>':''}</div>`+
      `<h4 class="c-title">${area.n}</h4>`+
      `<p class="c-desc">${unl ? area.d + ' Secret: ' + area.sec : 'Unlock: ' + area.req}</p>`+
      `<div class="c-foot"><button class="${isCur?'btn-mint':'btn-pri'} btn-sm" ${!unl?'disabled':''} onclick="cmd('/api/world/visit?a=${area.id}')">${unl?'Visit Area':'Locked'}</button></div>`;
    drawGameThumb(card.querySelector('canvas').getContext('2d'), 'world', area.id, 0.5);
    wg.appendChild(card);
  });
}

function renderProgression(){
  const p = S.prog || {};
  const a = S.arcade || {};
  const b = S.boss || {};
  $('achCountBadge').textContent = (p.achDone||0) + '/' + (p.achTotal||14) + ' Achievements';
  $('msnCountBadge').textContent = (p.msnDone||0) + '/3' + (p.day ? ' · ' + p.day : '');
  $('bossRankBadge').textContent = b.title || 'Rookie';

  $('msnList').innerHTML = (p.msn || []).map(m => {
    const pct = Math.min(100, Math.round(((m.p||0) / Math.max(1, m.g||1)) * 100));
    return `<div class="msn-item"><div class="msn-top"><span>${m.c?'&#9989; ':'&#9744; '}${m.t}</span><span class="mono">${m.p}/${m.g} · +${m.xp}XP</span></div>`+
      `<div class="sec-sub" style="margin:2px 0 5px">${m.d}</div><div class="bar-track"><div class="bar-fill" style="width:${pct}%"></div></div></div>`;
  }).join('') || '<div class="muted">No missions loaded yet.</div>';

  $('recStats').innerHTML = [
    ['Rank', a.rank || 'Unranked'],
    ['3-Round Best', (a.b3||0)+' pts'],
    ['5-Round Best', (a.b5||0)+' pts'],
    ['Boss Rush', a.brSec ? a.brSec+'s' : '--'],
    ['Cups Cleared', a.cups || 0],
    ['2P Record', (a.p1||0)+'-'+(a.p2||0)],
    ['Boss Wins', b.wins || 0],
    ['Best Combo', 'x'+(b.combo||0)]
  ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:14px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');

  $('achGrid').innerHTML = (p.ach || []).map(x =>
    `<div class="ach-card${x.u?' done':''}"><div class="msn-top"><span>${x.u?'&#127942;':'&#128274;'} ${x.n}</span><span class="badge ${x.u?'mint':''}">+${x.xp}</span></div>`+
    `<div class="sec-sub" style="margin:0">${x.d}${x.u&&x.dt?' · '+x.dt:''}</div></div>`
  ).join('');
}

function renderLyrics(){
  const st = S.status || {};
  const cur = st.presetIdx ?? 0;
  $('lrcNowBadge').textContent = (st.title || LRCS[cur] || 'DJ') + ' · ' + (st.tempoBpm || 118) + ' BPM';
  $('lrcGrid').innerHTML = LRCS.map((n, i) =>
    `<button class="${i===cur?'btn-pri':''} btn-sm" onclick="cmd('/api/sample?i=${i}')">${i+1}. ${n}</button>`
  ).join('');
}

// ===== SYNC HEADER & HERO FROM /api/status =====
function applyStatus(j){
  S.status = j;
  S.online = true;
  $('connDot').className = 'brand-dot';
  $('chipConn').textContent = 'Connected';
  $('chipConn').className = 'chip ok';
  $('evoBadge').textContent = (j.evoStage||'Baby Bot') + ' · Lvl ' + (j.evoLvl||1);
  $('chipMode').textContent = j.activeAnim || 'Pet';
  $('chipPers').textContent = j.persName || 'Playful';

  // Wi-Fi RSSI signal bars
  const rssi = typeof j.rssi === 'number' ? j.rssi : -99;
  const lvl = rssi > -55 ? 4 : (rssi > -68 ? 3 : (rssi > -78 ? 2 : (rssi > -88 ? 1 : 0)));
  $('sigBars').querySelectorAll('i').forEach((el, idx) => el.classList.toggle('on', idx < lvl));
  $('wifiTxt').textContent = j.wifiSsid ? (j.wifiSsid + ' ' + rssi + 'dBm') : (j.wifiState || 'Wi-Fi');

  $('chipBle').textContent = j.bleConnected ? 'BLE Connected' : 'BLE Ready';
  $('chipBle').className = 'chip ' + (j.bleConnected ? 'ok' : '');

  if (j.wifiIp) { $('chipIp').textContent = j.wifiIp; $('chipIp').classList.remove('hidden'); }
  else { $('chipIp').classList.add('hidden'); }

  // Show battery ONLY when a valid live or preview reading is available!
  if (j.batterySource === 'LIVE' || j.batterySource === 'PREVIEW') {
    const bs = j.batteryState || 'NORMAL';
    $('chipBatt').textContent = (j.batterySource==='PREVIEW'?'[Prev] ':'') + bs + ' ' + (j.batteryVolts||0).toFixed(2) + 'V (' + (j.batteryBars||0) + '/10)';
    $('chipBatt').className = 'chip ' + ((bs==='CHARGING'||bs==='FULL')?'ok':(bs==='LOW_WARNING'||bs==='CRITICAL_SHUTDOWN'?'bad':''));
    $('chipBatt').classList.remove('hidden');
  } else {
    $('chipBatt').classList.add('hidden');
  }

  // Hero metadata
  $('heroTitle').textContent = j.activeAnim || 'Pet';
  $('heroStateBadge').textContent = (j.gameMode && j.gameMode !== 'NONE') ? (j.gameMode + (j.paused ? ' PAUSED' : ' GAME')) : (j.locked ? 'LOCKED' : (j.quickSleep ? 'SLEEP' : 'ACTIVE'));
  $('mPers').textContent = j.persName || 'Playful';
  $('xpStage').textContent = (j.evoStage||'Baby Bot') + ' · Level ' + (j.evoLvl||1);
  $('xpVals').textContent = (j.evoXp||0) + ' / ' + (j.evoNext||50) + ' XP (' + (j.evoPct||0) + '%)';
  $('xpFill').style.width = Math.max(0, Math.min(100, j.evoPct||0)) + '%';

  $('btnAutoCycle').textContent = 'Auto-Cycle: ' + (j.autoCycle ? 'ON' : 'OFF');
  $('btnLock').textContent = 'Lock: ' + (j.locked ? 'ON' : 'OFF');
  $('btnSleep').textContent = j.quickSleep ? 'Wake Up' : 'Quick Sleep';
  $('gameCtrlBar').classList.toggle('hidden', !j.gameMode || j.gameMode === 'NONE');

  $('sysDiag').textContent = 'ESP32-C3 Live · Free Heap: ' + (j.freeHeap||0) + ' B · Max Block: ' + (j.maxBlk||0) + ' B · Battery Source: ' + (j.batterySource||'USB');
  updatePreviewBanner();
  renderLyrics();
}

function applyCustom(c){
  S.custom = c;
  $('mEye').textContent = c.eyeName || 'Classic';
  $('mAcc').textContent = c.accName || 'None';
  $('mThm').textContent = c.thmName || 'Classic';
  renderStudio();
}

function applyArcade(a){
  S.arcade = a;
  $('arcRankBadge').textContent = (a.rank || 'Unranked') + ' · ' + (a.modName || 'Classic');
  const sb = $('btnSecretVault');
  if (sb) { sb.textContent = a.secOpen ? 'Secret Vault *' : 'Secret Vault [Locked]'; sb.disabled = !a.secOpen; }
  renderArcade();
  renderProgression();
}

// ===== SAFE SEQUENTIAL POLLING (ZERO PARALLEL SOCKET STORMS ON ESP32-C3) =====
let pollBusy = false, pollTick = 0;
async function fetchJson(u){
  const r = await fetch(u);
  if (!r.ok) throw new Error(r.status);
  return r.json();
}

async function seqRefresh(all){
  if (pollBusy) return;
  pollBusy = true;
  try {
    const st = await fetchJson('/api/status');
    applyStatus(st);
    if (all || (pollTick % 5 === 0)) applyCustom(await fetchJson('/api/custom'));
    if (all || (pollTick % 5 === 1)) applyArcade(await fetchJson('/api/arcade'));
    if (all || (pollTick % 5 === 2)) { S.boss = await fetchJson('/api/boss'); renderArcade(); renderProgression(); }
    if (all || (pollTick % 5 === 3)) { S.world = await fetchJson('/api/world'); renderPersonalityAndWorld(); }
    if (all || (pollTick % 5 === 4)) { S.prog = await fetchJson('/api/progression'); renderProgression(); }
    if (all) renderAnimGallery();
    pollTick++;
  } catch (e) {
    S.online = false;
    $('connDot').className = 'brand-dot off';
    $('chipConn').textContent = 'Offline / Reconnecting';
    $('chipConn').className = 'chip bad';
    updatePreviewBanner();
  } finally {
    pollBusy = false;
  }
}

// ===== INITIALIZE UI =====
renderAnimTabs();
renderAnimGallery();
renderArcade();
renderStudio();
renderPersonalityAndWorld();
renderProgression();
renderLyrics();
requestAnimationFrame(renderHeroCanvas);

// Support offline/mock preview injection if window.__MOCK_DATA__ is provided (never active on ESP32!)
if (window.__MOCK_DATA__) {
  const m = window.__MOCK_DATA__;
  applyStatus(m.status); applyCustom(m.custom); applyArcade(m.arcade);
  S.boss = m.boss; S.world = m.world; S.prog = m.prog;
  renderAnimGallery(); renderArcade(); renderPersonalityAndWorld(); renderProgression();
} else {
  seqRefresh(true);
  setInterval(() => seqRefresh(false), 5500);
}

})();
