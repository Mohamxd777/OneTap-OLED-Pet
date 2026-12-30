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

const BOND_LVLS = [
  {lvl:0,n:'New Companion',pts:0,xp:0,perk:'Warm hello greetings'},
  {lvl:1,n:'Familiar Pal',pts:40,xp:30,perk:'Playful idle winks & notes'},
  {lvl:2,n:'Trusted Buddy',pts:120,xp:45,perk:'Heartfelt bond captions'},
  {lvl:3,n:'Close Partner',pts:260,xp:65,perk:'Rare starry bond emotes'},
  {lvl:4,n:'Legendary Bond',pts:480,xp:100,perk:'Soulmate greetings & aura'}
];
const LEG_RARS = ['Common','Uncommon','Rare','Epic','Mythic'];
const LEG_EXHIBITS = [
  {id:0,n:'Bronze Crest',cat:'Trophy',rar:0,xp:20,cond:'Unlock 5+ Bronze achievements',d:'First shelf of bronze DeskBuddy honours.'},
  {id:1,n:'Silver Medal',cat:'Trophy',rar:1,xp:30,cond:'Unlock 3+ Silver achievement tiers',d:'Polished silver medallion of steady skill.'},
  {id:2,n:'Gold Chalice',cat:'Trophy',rar:2,xp:45,cond:'Unlock 2+ Gold achievement tiers',d:'Gleaming gold chalice earned through mastery.'},
  {id:3,n:'Platinum Relic',cat:'Trophy',rar:4,xp:80,cond:'Reach Platinum on any achievement',d:'Starlight relic celebrating pinnacle mastery.'},
  {id:4,n:'Champion Cup',cat:'Trophy',rar:2,xp:35,cond:'Complete an Arcade Championship Cup',d:'Engraved trophy from the Arcade Championship.'},
  {id:5,n:'Bug Core Shard',cat:'Combat',rar:1,xp:25,cond:'Defeat Glitch Bug in Boss Arena',d:'Stabilized pixel fragment from Glitch Bug.'},
  {id:6,n:'Glacier Heart',cat:'Combat',rar:2,xp:35,cond:'Defeat Frost Golem in Boss Arena',d:'Crystalline ice shard that never melts.'},
  {id:7,n:'Bass Crown',cat:'Combat',rar:3,xp:60,cond:'Defeat all 3 Bosses (Desk Legend)',d:'Resonant crown claimed from Mega DJ Bot.'},
  {id:8,n:'Scarf Keepsake',cat:'World',rar:1,xp:25,cond:'Visit Penguin Winter or Penguin Glacier',d:'Miniature woven winter scarf from the snow.'},
  {id:9,n:'5-Star Atlas',cat:'World',rar:3,xp:60,cond:'Discover all 5 Living World secrets',d:'Complete star chart linking all 5 realms.'},
  {id:10,n:'Evo Prism',cat:'Legacy',rar:2,xp:35,cond:'Evolve to Buddy Bot or Elite Bot',d:'Refracting prism marking DeskBuddy evolution.'},
  {id:11,n:'Dev Core Chip',cat:'Legacy',rar:3,xp:55,cond:'Unlock the Secret Developer Vault',d:'Hidden silicon artifact from the Vault.'},
  {id:12,n:'Bond Locket',cat:'Legacy',rar:2,xp:40,cond:'Reach Trusted Buddy Bond (Level 3+)',d:'Warm keepsake of lasting companionship.'},
  {id:13,n:'Starlight Tome',cat:'Story',rar:4,xp:75,cond:'Unlock Story Chapter 5 (Starlight Legacy)',d:'Chronicle preserving your entire Living Legacy.'}
];
const LEG_STORIES = [
  {ch:0,area:0,t:'Meadow Awakening',a:'Cozy Meadow',fx:'Meadow sparkflies',req:'Always unlocked',d:'DeskBuddy wakes beside its desk home where Cat, Puppy & Bunny gather around the first glowing beacon.'},
  {ch:1,area:1,t:'The Frozen Echo',a:'Penguin Glacier',fx:'Polar aurora sky',req:'Visit Glacier, 2 World Secrets, or Familiar Bond',d:'Frost crystals sealed ancient melodies under the ice while playful penguins kept DeskBuddy warm.'},
  {ch:2,area:2,t:'Woodland Lanterns',a:'Whisper Woods',fx:'Glowing lantern',req:'3 Achievements, 2 World Secrets, or Buddy Bot',d:'Owl, Fox & Bear guard the forest fireflies that guide lost rhythms from the glacier toward the city.'},
  {ch:3,area:3,t:'Rhythm Overdrive',a:'Neon DJ Plaza',fx:'Stage spotlights',req:'1 Boss Cleared, 1 Cup, or 3 World Secrets',d:'Corrupted signal bosses disrupted the Plaza beat — defeating them restores neon harmony across the dancefloor.'},
  {ch:4,area:4,t:'Starlight Legacy',a:'Starlight Peak',fx:'Twin star halo',req:'4 World Secrets, 3 Bosses, Close Bond, or Elite Bot',d:'All five realms unite beneath the Starlight Observatory, turning your shared memories into living constellations.'}
];

const GHOST_SPECS = [
  {s:0,g:0,n:'Flappy Bird',u:'pipes',m:'Pace 2.5s',low:false},
  {s:1,g:1,n:'Chrome Dino',u:'dist',m:'Pace 2.5s',low:false},
  {s:2,g:3,n:'Snake',u:'pts',m:'Pace 2.5s',low:false},
  {s:3,g:4,n:'Breakout',u:'bricks',m:'Pace 2.5s',low:false},
  {s:4,g:5,n:'Space Blaster',u:'kills',m:'Pace 2.5s',low:false},
  {s:5,g:6,n:'Meteor Dodge',u:'dodge',m:'Pace 2.5s',low:false},
  {s:6,g:7,n:'Reaction Test',u:'ms',m:'ms Bench',low:true},
  {s:7,g:8,n:'DJ Beat Drop',u:'beats',m:'Pace 2.5s',low:false},
  {s:8,g:10,n:'Memory Seq',u:'pts',m:'Milestone',low:false}
];

// ===== LIVE STATE =====
const S = {
  online: false,
  status: null,
  custom: null,
  prog: null,
  boss: null,
  world: null,
  arcade: null,
  legacy: null,
  ghost: null,
  backup: null,
  bakLocalRaw: null,
  bakLocalValid: false,
  bakPollId: null,
  animCat: 'All',
  arcadeTab: '1p',
  studioTab: 'thm',
  achFilter: 'all',
  legTab: 'bond',
  legCat: 'All',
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
  const gBan = $('ghostBanner');
  grid.innerHTML = '';
  if (gBan) gBan.classList.toggle('hidden', S.arcadeTab !== 'ghost');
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
  } else if (S.arcadeTab === 'mod') {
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
  } else {
    // Phase 6: Personal Ghost Rival (9 compatible Classic 1P games; real NVS data only!)
    const gh = S.ghost || {set:0,tot:9,wins:0,runs:0,streak:0,lastGame:'None',lastOut:'NONE',lastDelta:0,games:[]};
    if (gBan) {
      const dTxt = gh.lastDelta > 0 ? ('+' + gh.lastDelta) : (gh.lastDelta < 0 ? String(gh.lastDelta) : '--');
      gBan.innerHTML =
        `<div class="msn-top"><span>&#128123; Personal Ghost Rival &middot; Race Your Own Best Classic Runs</span><span class="badge vio">${gh.set||0}/${gh.tot||9} Ghosts Active</span></div>`+
        `<div class="gh-stats">`+
          `<div class="stat-tile"><div class="stat-n" style="font-size:15px">${gh.wins||0}</div><div class="stat-l">Ghosts Beaten</div></div>`+
          `<div class="stat-tile"><div class="stat-n" style="font-size:15px">${gh.runs||0}</div><div class="stat-l">Classic Runs</div></div>`+
          `<div class="stat-tile"><div class="stat-n" style="font-size:15px">${gh.streak||0}x</div><div class="stat-l">Best PB Streak</div></div>`+
          `<div class="stat-tile"><div class="stat-n" style="font-size:13px">${gh.lastGame||'None'}</div><div class="stat-l">${gh.lastOut||'NONE'} (${dTxt})</div></div>`+
        `</div>`+
        `<div class="gh-note">Excluded intentionally: Ping Pong 1P &amp; Tennis 1P (fixed CPU sets), 2P Versus (human duels), Boss Arena (own time records), and Modified runs (isolated from Ghost NVS).</div>`;
    }
    const gList = gh.games || [];
    GHOST_SPECS.forEach(sp => {
      const r = gList[sp.s] || {has:0,best:0,prev:0,last:0,dur:0,w:0,att:0,st:0,dt:0};
      const fmt = v => (r.has && v > 0) ? (sp.low ? (v + 'ms') : String(v)) : '--';
      const imp = (r.has && r.prev > 0) ? (sp.low ? (r.prev - r.best) : (r.best - r.prev)) : 0;
      const impTxt = imp > 0 ? (sp.low ? ('-' + imp + 'ms') : ('+' + imp)) : '--';
      const card = document.createElement('div');
      card.className = 'card' + (r.has ? ' active-card' : '');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${sp.m}</span><span class="thumb-tag r ${r.has?'mint':'amber'}">${r.has ? ('PB ' + fmt(r.best)) : 'NO GHOST'}</span></div>`+
        `<h4 class="c-title">${sp.n}<span class="badge">${r.w||0}W/${r.att||0}R</span></h4>`+
        (r.has
          ? `<div class="gh-kv">`+
              `<div class="gh-cell"><b>${fmt(r.best)}</b>Best</div>`+
              `<div class="gh-cell"><b>${fmt(r.prev)}</b>Prev PB</div>`+
              `<div class="gh-cell"><b class="${imp>0?'gh-delta-pos':''}">${impTxt}</b>Gain</div>`+
            `</div>`+
            `<div class="achm-meta"><span>Latest: <b>${fmt(r.last)}</b> (${(r.dur/10).toFixed(1)}s)</span><span class="mono">${r.dt||''}</span></div>`
          : `<p class="c-desc">No Ghost recorded yet — finish 1 Classic run on DeskBuddy to create your rival.</p>`) +
        `<div class="c-foot"><button class="btn-pri btn-sm" data-go="1">Race Ghost (1P)</button></div>`;
      drawGameThumb(card.querySelector('canvas').getContext('2d'), '1p', sp.g, 0.5);
      card.querySelector('[data-go]').onclick = () => cmd('/api/game?m=1p&i=' + sp.g);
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
  renderLegacy();
}

function drawExhibitThumb(ctx, id, unl){
  clearOled(ctx);
  const col = unl ? '#35f3ff' : '#3d536b';
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.5;
  if (!unl) {
    ctx.strokeRect(42, 12, 44, 40);
    ctx.font = 'bold 20px monospace'; ctx.fillText('?', 58, 39);
    return;
  }
  if (id <= 2 || id === 4) { drawGameThumb(ctx, 'cup', id === 4 ? 1 : 2, 0.5); return; }
  if (id === 3 || id === 10) {
    ctx.beginPath(); ctx.moveTo(64,8); ctx.lineTo(86,32); ctx.lineTo(64,56); ctx.lineTo(42,32); ctx.closePath(); ctx.stroke();
    fillCircle(ctx, 64, 32, 6, '#b8a0ff');
  } else if (id === 5) { drawGameThumb(ctx, 'boss', 0, 0.5); }
  else if (id === 6) { drawGameThumb(ctx, 'boss', 1, 0.5); }
  else if (id === 7) { drawAccessoryOverlay(ctx, 5, 0.5, '#ffbe55'); drawGameThumb(ctx, 'boss', 2, 0.5); }
  else if (id === 8) { drawAnimalScene(ctx, 0, 0.5); }
  else if (id === 9) { drawGameThumb(ctx, 'world', 4, 0.5); }
  else if (id === 11) {
    ctx.strokeRect(40, 14, 48, 36); ctx.fillRect(54, 24, 20, 16);
    for (let x = 44; x <= 84; x += 8) { ctx.fillRect(x, 8, 2, 6); ctx.fillRect(x, 50, 2, 6); }
  } else if (id === 12) {
    fillCircle(ctx, 54, 26, 12, '#ff7c98'); fillCircle(ctx, 74, 26, 12, '#ff7c98');
    ctx.fillStyle = '#ff7c98'; ctx.beginPath(); ctx.moveTo(43,31); ctx.lineTo(85,31); ctx.lineTo(64,54); ctx.closePath(); ctx.fill();
  } else {
    ctx.strokeRect(30, 10, 68, 44); ctx.beginPath(); ctx.moveTo(64,10); ctx.lineTo(64,54); ctx.stroke();
    ctx.fillRect(38, 20, 18, 2); ctx.fillRect(38, 28, 18, 2); ctx.fillRect(72, 20, 18, 2); ctx.fillRect(72, 28, 18, 2);
  }
}

window.setLegacyTab = function(t){
  S.legTab = t;
  document.querySelectorAll('#legTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.ltab === t));
  renderLegacy();
};
window.setLegacyCat = function(c){ S.legCat = c; renderLegacy(); };

function renderLegacy(){
  const box = $('legContent');
  if (!box) return;
  const lg = S.legacy || {bondLvl:0,bondName:'New Companion',bondPerk:'Warm hello greetings',bondPts:0,bondNext:40,bondPct:0,exhDone:0,exhTot:14,exhMask:0,exhDt:[],storyDone:1,storyTot:5,storyMask:1,storyDt:[]};
  if ($('legBondBadge'))  $('legBondBadge').textContent = lg.bondName || 'New Companion';
  if ($('legExhBadge'))   $('legExhBadge').textContent  = (lg.exhDone||0) + '/' + (lg.exhTot||14) + ' Museum';
  if ($('legStoryBadge')) $('legStoryBadge').textContent= (lg.storyDone||1) + '/' + (lg.storyTot||5) + ' Story';

  if (S.legTab === 'bond') {
    const isMax = (lg.bondLvl || 0) >= 4;
    box.innerHTML =
      `<div class="leg-bond-hero">`+
        `<div class="msn-top"><span>&#128150; ${lg.bondName||'New Companion'} (Level ${(lg.bondLvl||0)+1}/5)</span><span class="mono">${isMax ? (lg.bondPts||0)+' pts (MAX)' : (lg.bondPts||0)+' / '+(lg.bondNext||40)+' pts ('+(lg.bondPct||0)+'%)'}</span></div>`+
        `<div class="sec-sub" style="margin:3px 0 7px">Active Reaction Perk: <b>${lg.bondPerk||'Warm hello greetings'}</b> &middot; Cooldown-gated interactions: ${lg.qInt||0}</div>`+
        `<div class="bar-track"><div class="bar-fill" style="width:${Math.max(0,Math.min(100,lg.bondPct||0))}%"></div></div>`+
      `</div>`+
      `<div class="leg-bond-grid">` + BOND_LVLS.map(b => {
        const done = (lg.bondLvl || 0) >= b.lvl;
        const cur  = (lg.bondLvl || 0) === b.lvl;
        return `<div class="leg-lvl${done?' on':''}${cur?' cur':''}">`+
          `<div class="msn-top"><span>Lv${b.lvl+1} ${b.n}</span><span class="badge ${done?'mint':''}">${b.pts}pt</span></div>`+
          `<div class="sec-sub" style="margin:0">${b.perk}${b.xp?' · +'+b.xp+' XP':''}</div>`+
        `</div>`;
      }).join('') + `</div>`;
  } else if (S.legTab === 'museum') {
    const cats = ['All','Trophy','Combat','World','Legacy','Story'];
    const pills = `<div class="tabs" style="margin-bottom:8px">` +
      cats.map(c => `<button class="tab${S.legCat===c?' act':''}" onclick="setLegacyCat('${c}')">${c}</button>`).join('') + `</div>`;
    box.innerHTML = pills + `<div id="legExhGrid" class="leg-exh-grid"></div>`;
    const grid = $('legExhGrid');
    const mask = lg.exhMask || 0;
    const dts  = lg.exhDt || [];
    LEG_EXHIBITS.filter(e => S.legCat === 'All' || e.cat === S.legCat).forEach(e => {
      const unl = (mask & (1 << e.id)) !== 0;
      const dt  = dts[e.id] || 0;
      const card = document.createElement('div');
      card.className = 'card' + (unl ? ' active-card' : ' locked-card');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${e.cat}</span><span class="thumb-tag r ${unl?'mint':'coral'}">${unl?'OWNED':'LOCKED'}</span></div>`+
        `<h4 class="c-title">${e.n}<span class="leg-rar r${e.rar}">${LEG_RARS[e.rar]}</span></h4>`+
        `<p class="c-desc">${unl ? e.d : ('Unlock: ' + e.cond)}</p>`+
        `<div class="achm-meta"><span>+${e.xp} XP</span>${unl && dt ? '<span class="mono">'+dt+'</span>' : ''}</div>`;
      drawExhibitThumb(card.querySelector('canvas').getContext('2d'), e.id, unl);
      grid.appendChild(card);
    });
  } else {
    const smask = lg.storyMask ?? 1;
    const sdts  = lg.storyDt || [];
    let curCh = 0;
    for (let i = 0; i < LEG_STORIES.length; i++) if (smask & (1 << i)) curCh = i;
    const nextCh = LEG_STORIES.find(c => (smask & (1 << c.ch)) === 0);
    box.innerHTML =
      `<div class="sec-sub" style="margin-bottom:8px">Current Chapter: <b>Ch.${curCh+1} ${LEG_STORIES[curCh].t}</b> &middot; ` +
      (nextCh ? ('Next Milestone: Ch.' + (nextCh.ch+1) + ' (' + nextCh.req + ')') : 'All 5 Living World Story Chapters Unlocked!') + `</div>` +
      `<div class="leg-story-list">` + LEG_STORIES.map(c => {
        const unl = (smask & (1 << c.ch)) !== 0;
        const isCur = (c.ch === curCh);
        return `<div class="leg-ch${unl?' on':''}${isCur?' cur':''}">`+
          `<div class="msn-top"><span>Ch.${c.ch+1}: ${c.t}</span><span class="badge ${unl?'mint':'coral'}">${unl?'OPEN':'LOCKED'}</span></div>`+
          `<div class="sec-sub" style="margin:0">Area: <b>${c.a}</b> &middot; World Evolution: <b>${c.fx}</b></div>`+
          `<div class="sec-sub" style="margin:0;color:var(--txt)">${unl ? c.d : ('Unlock: ' + c.req)}</div>`+
          `<div class="achm-meta"><span>${sdts[c.ch] ? 'Unlocked '+sdts[c.ch] : ''}</span><button class="btn-sm" ${!unl?'disabled':''} onclick="cmd('/api/world/visit?a=${c.area}')">Visit ${c.a}</button></div>`+
        `</div>`;
      }).join('') + `</div>`;
  }
}

const TIER_NAMES = ['Locked','Bronze','Silver','Gold','Platinum'];
const TIER_SHORT = ['B','S','G','P'];
window.setAchFilter = function(f){
  S.achFilter = f;
  document.querySelectorAll('#achFilterTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.afil === f));
  renderProgression();
};

function renderProgression(){
  const p = S.prog || {};
  const a = S.arcade || {};
  const b = S.boss || {};
  const tiersDone = p.tiersDone ?? (p.achDone || 0);
  const tiersTot  = p.tiersTotal || 56;
  const platDone  = p.platDone || 0;
  const mastPct   = p.masteryPct ?? Math.round((tiersDone * 100) / Math.max(1, tiersTot));

  $('achCountBadge').textContent = (p.achDone||0) + '/' + (p.achTotal||14) + ' · ' + mastPct + '% Mastery';
  if ($('achTierBadge'))   $('achTierBadge').textContent = tiersDone + '/' + tiersTot + ' Tiers';
  if ($('achPlatBadge'))   $('achPlatBadge').textContent = platDone + '/' + (p.achTotal||14) + ' Platinum';
  if ($('achMasteryFill')) $('achMasteryFill').style.width = Math.max(0, Math.min(100, mastPct)) + '%';
  if ($('achMasterySub'))  $('achMasterySub').textContent = 'Overall Mastery: ' + mastPct + '% · Bronze \u2192 Silver \u2192 Gold \u2192 Platinum (exact-once NVS rewards)';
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

  const allAch = p.ach || [];
  const filtered = allAch.filter(x => {
    const t = x.t ?? (x.u ? 1 : 0);
    if (S.achFilter === 'plat') return t === 4;
    if (S.achFilter === 'gold') return t >= 3;
    if (S.achFilter === 'silv') return t >= 2;
    if (S.achFilter === 'brz')  return t >= 1;
    if (S.achFilter === 'prog') return t < 4;
    return true;
  });

  $('achGrid').innerHTML = filtered.map(x => {
    const t   = x.t ?? (x.u ? 1 : 0);
    const cur = x.cur ?? (x.u ? 1 : 0);
    const th  = x.th || [1, 5, 15, 35];
    const rx  = x.rx || [x.xp || 25, 50, 80, 140];
    const nxt = x.nx ?? th[Math.min(3, t)];
    const pct = Math.max(0, Math.min(100, x.pc ?? (t * 25)));
    const isPlat = (t === 4);
    const icon = isPlat ? '&#128081;' : (t >= 3 ? '&#127942;' : (t >= 1 ? '&#129351;' : '&#128274;'));
    const nextLbl = isPlat
      ? ('PLATINUM · Title: ' + (x.rt || 'Master'))
      : ('Next ' + TIER_NAMES[t + 1] + ': ' + cur + '/' + nxt + ' (+' + rx[t] + ' XP)');
    const steps = th.map((goal, idx) => {
      const done = (t >= idx + 1);
      return `<div class="achm-step${done ? ' on s'+(idx+1) : ''}"><b>${TIER_SHORT[idx]} ${goal}</b>+${rx[idx]}</div>`;
    }).join('');
    return `<div class="achm-card t${t}">`+
      `<div class="msn-top"><span>${icon} ${x.n}</span><span class="achm-tier t${t}">${TIER_NAMES[t]}</span></div>`+
      `<div class="sec-sub" style="margin:0">${x.d}</div>`+
      `<div class="achm-meta"><span class="mono">${isPlat ? 'MAXED ('+cur+')' : cur+' / '+nxt}</span><span class="mono">${pct}%</span></div>`+
      `<div class="bar-track"><div class="bar-fill achm-fill-t${Math.max(1,t)}" style="width:${pct}%"></div></div>`+
      `<div class="achm-steps">${steps}</div>`+
      `<div class="achm-meta"><span>${nextLbl}</span>${x.dt ? '<span class="mono">'+x.dt+'</span>' : ''}</div>`+
    `</div>`;
  }).join('') || '<div class="muted">No achievements match this filter yet.</div>';
}

function renderLyrics(){
  const st = S.status || {};
  const cur = st.presetIdx ?? 0;
  $('lrcNowBadge').textContent = (st.title || LRCS[cur] || 'DJ') + ' · ' + (st.tempoBpm || 118) + ' BPM';
  $('lrcGrid').innerHTML = LRCS.map((n, i) =>
    `<button class="${i===cur?'btn-pri':''} btn-sm" onclick="cmd('/api/sample?i=${i}')">${i+1}. ${n}</button>`
  ).join('');
}

// ===== PHASE 7: SAVE & RESTORE CENTER =====
function renderBackup(){
  const b = S.backup || {};
  const state = b.state || 'READY';
  const badge = $('bakStateBadge');
  if (badge) {
    badge.textContent = state;
    badge.className = 'bak-state ' + (
      state === 'AWAITING_CONFIRM' ? 's-wait' :
      state === 'IN_PROGRESS'      ? 's-run'  :
      state === 'COMPLETED'        ? 's-done' :
      state === 'REJECTED'         ? 's-rej'  : 's-ready'
    );
  }
  if ($('bakVerBadge')) $('bakVerBadge').textContent = (b.fmt || 'DB_BAK') + ' v' + (b.ver || 1);
  if ($('bakStats')) {
    $('bakStats').innerHTML = [
      ['Format', (b.fmt || 'DB_BAK') + ' v' + (b.ver || 1)],
      ['Target', b.compat || 'ESP32C3_V2'],
      ['Safety Snap', b.safeSnap ? ('Saved' + (b.safeDay ? ' ' + b.safeDay : '')) : 'None yet'],
      ['Last Export', b.expCrc ? ('#' + b.expCrc) : 'Not exported']
    ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:13px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
  }

  const awaiting = (state === 'AWAITING_CONFIRM');
  const cb = $('bakConfirmBanner');
  if (cb) cb.classList.toggle('hidden', !awaiting);
  if (awaiting) {
    const pv = b.prev || {};
    if ($('bakCountdown')) $('bakCountdown').textContent = (b.remSec ?? 0) + 's left';
    if ($('bakDevicePreview')) {
      $('bakDevicePreview').textContent =
        'Staged CRC #' + (pv.crc || '--------') + ' · ' + (pv.sec || 10) + '/10 sections · Lvl ' + (pv.lvl || 1) +
        ' (' + (pv.xp || 0) + ' XP) · Tiers ' + (pv.tiers || 0) + '/56 · Bond ' + (pv.bond || 0) + ' · Ghosts ' + (pv.gh || 0) + '/9';
    }
    if (!S.bakPollId) {
      S.bakPollId = setInterval(async () => {
        try {
          S.backup = await fetchJson('/api/backup/status');
          renderBackup();
          if (S.backup.state !== 'AWAITING_CONFIRM') {
            clearInterval(S.bakPollId); S.bakPollId = null;
            if (S.backup.state === 'COMPLETED') toast('Restore completed! DeskBuddy reloading...', 'ok');
            else if (S.backup.state === 'REJECTED') toast('Restore cancelled/rejected: ' + (S.backup.reason || ''), 'err');
          }
        } catch (e) {}
      }, 1500);
    }
  } else if (S.bakPollId) {
    clearInterval(S.bakPollId); S.bakPollId = null;
  }

  if ($('bakStatusNote')) {
    const why = b.reason ? (' · ' + b.reason) : '';
    $('bakStatusNote').textContent = 'State: ' + state + why + ' · Wi-Fi credentials & secrets are excluded by design.';
  }
}

window.exportBackup = async function(){
  try {
    toast('Creating local progression backup...', 'ok');
    const r = await fetch('/api/backup/export');
    if (!r.ok) throw new Error('HTTP ' + r.status);
    const txt = await r.text();
    const obj = JSON.parse(txt);
    const blob = new Blob([txt], { type: 'application/json' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    const day = obj.day || 'local';
    a.href = url;
    a.download = `deskbuddy_backup_v${obj.ver||1}_${day}.json`;
    document.body.appendChild(a);
    a.click();
    a.remove();
    URL.revokeObjectURL(url);
    toast('Backup exported (CRC #' + (obj.crc || 'ok') + ')', 'ok');
    try { S.backup = await fetchJson('/api/backup/status'); renderBackup(); } catch (e) {}
  } catch (e) {
    toast('Export failed: ' + (e.message || e), 'err');
  }
};

window.inspectBackupFile = function(ev){
  const file = ev && ev.target && ev.target.files && ev.target.files[0];
  if (!file) return;
  const rd = new FileReader();
  rd.onload = () => {
    const raw = String(rd.result || '');
    const box = $('bakInspectBox');
    const btn = $('btnBakStage');
    const compat = $('bakFileCompat');
    const grid = $('bakFileGrid');
    const msg = $('bakFileMsg');
    $('bakFileTitle').textContent = file.name + ' (' + raw.length + ' B)';
    box.classList.remove('hidden');
    S.bakLocalRaw = null;
    S.bakLocalValid = false;
    btn.disabled = true;

    try {
      const o = JSON.parse(raw);
      const req = ['evo','pers','prog','cust','boss','world','arc','leg','ghost','hs'];
      const sec = o.sec || {};
      const present = req.filter(k => sec[k] !== undefined && sec[k] !== null);
      const fmtOk = (o.fmt === 'DB_BAK' && o.ver === 1 && o.compat === 'ESP32C3_V2');
      const crcOk = (typeof o.crc === 'string' && /^[0-9a-fA-F]{8}$/.test(o.crc));
      const allOk = fmtOk && crcOk && present.length === req.length;
      const meta = o.meta || {};
      compat.textContent = allOk ? 'COMPATIBLE' : 'INVALID / INCOMPATIBLE';
      compat.className = 'badge ' + (allOk ? 'mint' : 'coral');
      grid.innerHTML = [
        ['Version', (o.fmt || '?') + ' v' + (o.ver ?? '?')],
        ['Created', o.day || 'No NTP Date'],
        ['Sections', present.length + '/10'],
        ['CRC', o.crc ? ('#' + o.crc) : 'Missing'],
        ['Evo Lvl', 'Lvl ' + (meta.evoLvl ?? sec.evo?.lvl ?? '?')],
        ['Tiers', (meta.tiers ?? '?') + '/56'],
        ['Bond', (meta.bond ?? '?') + ' pts'],
        ['Ghosts', (meta.ghosts ?? '?') + '/9']
      ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:12.5px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
      if (allOk) {
        S.bakLocalRaw = raw;
        S.bakLocalValid = true;
        btn.disabled = false;
        msg.textContent = 'Client structure check passed. Click "Stage for Physical Confirmation" to run full ESP32 checksum validation and prompt GPIO4 confirmation.';
      } else {
        const missing = req.filter(k => sec[k] === undefined);
        msg.textContent = 'Rejected locally: ' + (!fmtOk ? 'Incompatible format/version. ' : '') + (!crcOk ? 'Missing/bad CRC. ' : '') + (missing.length ? ('Missing sections: ' + missing.join(', ')) : '');
      }
    } catch (err) {
      compat.textContent = 'CORRUPT JSON';
      compat.className = 'badge coral';
      grid.innerHTML = '';
      msg.textContent = 'File is not valid JSON: ' + err.message;
    }
  };
  rd.readAsText(file);
};

window.clearSelectedBackup = function(){
  S.bakLocalRaw = null;
  S.bakLocalValid = false;
  if ($('bakFileInput')) $('bakFileInput').value = '';
  if ($('bakInspectBox')) $('bakInspectBox').classList.add('hidden');
  if ($('btnBakStage')) $('btnBakStage').disabled = true;
};

window.stageSelectedBackup = async function(){
  if (!S.bakLocalValid || !S.bakLocalRaw) return;
  try {
    const r = await fetch('/api/backup/stage', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: S.bakLocalRaw
    });
    const j = await r.json();
    S.backup = j;
    renderBackup();
    if (r.ok) {
      toast('Backup validated! Hold GPIO4 on DeskBuddy to confirm restore.', 'ok');
    } else {
      toast('Device rejected backup: ' + (j.reason || 'Validation failed'), 'err');
    }
  } catch (e) {
    toast('Stage request failed: ' + (e.message || e), 'err');
  }
};

window.cancelBackupRestore = async function(){
  try {
    const r = await fetch('/api/backup/cancel');
    if (r.ok) S.backup = await r.json();
    renderBackup();
    toast('Staged restore cancelled.', 'ok');
  } catch (e) {
    toast('Cancel failed', 'err');
  }
};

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
    if (all || (pollTick % 8 === 0)) applyCustom(await fetchJson('/api/custom'));
    if (all || (pollTick % 8 === 1)) applyArcade(await fetchJson('/api/arcade'));
    if (all || (pollTick % 8 === 2)) { S.boss = await fetchJson('/api/boss'); renderArcade(); renderProgression(); }
    if (all || (pollTick % 8 === 3)) { S.world = await fetchJson('/api/world'); renderPersonalityAndWorld(); }
    if (all || (pollTick % 8 === 4)) { S.prog = await fetchJson('/api/progression'); renderProgression(); }
    if (all || (pollTick % 8 === 5)) { S.legacy = await fetchJson('/api/legacy'); renderLegacy(); }
    if (all || (pollTick % 8 === 6)) { S.ghost = await fetchJson('/api/ghost'); if (S.arcadeTab === 'ghost') renderArcade(); }
    if (all || (pollTick % 8 === 7)) { S.backup = await fetchJson('/api/backup/status'); renderBackup(); }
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
renderBackup();
requestAnimationFrame(renderHeroCanvas);

// Support offline/mock preview injection if window.__MOCK_DATA__ is provided (never active on ESP32!)
if (window.__MOCK_DATA__) {
  const m = window.__MOCK_DATA__;
  applyStatus(m.status); applyCustom(m.custom); applyArcade(m.arcade);
  S.boss = m.boss; S.world = m.world; S.prog = m.prog; S.legacy = m.legacy; S.ghost = m.ghost; S.backup = m.backup;
  renderAnimGallery(); renderArcade(); renderPersonalityAndWorld(); renderProgression(); renderLegacy(); renderBackup();
} else {
  seqRefresh(true);
  setInterval(() => seqRefresh(false), 5500);
}

})();
