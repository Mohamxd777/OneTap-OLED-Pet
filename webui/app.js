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

const ID_PRESETS = [
  {id:0,n:'Cozy',req:'Always unlocked',d:'Winter Ice · Scarf · Cozy Eyes · Snow Dust · Subtle',thm:1,acc:1,eye:2,emo:7,fx:2,aura:0},
  {id:1,n:'Playful',req:'Always unlocked',d:'Classic · Sparkle Eyes · Sparkles · Party Idle · Expressive',thm:0,acc:0,eye:1,emo:1,fx:1,aura:0},
  {id:2,n:'Explorer',req:'3+ Secrets or Explorer Path',d:'Forest · Beanie · Fireflies · Animals Idle · Balanced',thm:2,acc:2,eye:1,emo:0,fx:3,aura:0},
  {id:3,n:'Champion',req:'1+ Boss or Champion Path',d:'Retro · Shades · Cyber Eyes · Pulse Ticks · Expressive',thm:4,acc:3,eye:3,emo:12,fx:4,aura:1},
  {id:4,n:'Dreamer',req:'Trusted Bond or Dreamer Path',d:'Space · DJ Phones · Sparkle Eyes · Soulbound Greeting',thm:3,acc:4,eye:1,emo:11,fx:1,aura:1},
  {id:5,n:'Celestial',req:'Ascension R2+ or Resonance R2+',d:'Space · Elite Crown · Royal Eyes · Celestial Aura',thm:3,acc:5,eye:4,emo:1,fx:5,aura:5}
];

const ID_EXPRS = [
  {id:0,n:'Happy Smile',cat:'Core',emo:1,aura:0,req:'Always unlocked',d:'Warm joyful DeskBuddy smile'},
  {id:1,n:'Curious Gaze',cat:'Core',emo:0,aura:0,req:'Always unlocked',d:'Classic attentive wide eyes'},
  {id:2,n:'Cozy Sleepy',cat:'Core',emo:7,aura:0,req:'Always unlocked',d:'Relaxed heavy lids & gentle zZ'},
  {id:3,n:'Playful Wink',cat:'Core',emo:10,aura:0,req:'Always unlocked',d:'Cheeky single-eye wink'},
  {id:4,n:'Bright Surprise',cat:'Core',emo:6,aura:0,req:'Always unlocked',d:'Wide startled wonder eyes'},
  {id:5,n:'Focused Lock',cat:'Core',emo:8,aura:0,req:'Always unlocked',d:'Calm deep-work narrow gaze'},
  {id:6,n:'Proud Shades',cat:'Core',emo:12,aura:1,req:'1+ Boss or 5+ Achievements',d:'Victory shades & corner sparkle'},
  {id:7,n:'Meadow Blush',cat:'Rare',emo:13,aura:2,req:'3+ Living World Secrets',d:'Timid rosy cheeks & meadow glint'},
  {id:8,n:'Starry Wonder',cat:'Rare',emo:11,aura:1,req:'Buddy Bot Evolution',d:'Sparkling star-struck gaze'},
  {id:9,n:'Soulbound Love',cat:'Bond',emo:2,aura:3,req:'Trusted Bond (Lv3+)',d:'Twin hearts with floating bond aura'},
  {id:10,n:'Ascended Glow',cat:'Evolution',emo:11,aura:4,req:'Evolution Ascension R1+',d:'Starry eyes beneath an orbital halo'},
  {id:11,n:'Celestial Crown',cat:'Evolution',emo:1,aura:5,req:'Ascension R2+ & Resonance R2+',d:'Radiant smile with constellation crest'}
];

const ID_GREETS = [
  {id:0,n:'Warm',cap:'"Hi buddy!"',req:'Always'},
  {id:1,n:'Cozy',cap:'"Cozy desk vibes"',req:'Always'},
  {id:2,n:'Hype',cap:'"Ready to win!"',req:'Always'},
  {id:3,n:'Explorer',cap:'"Realm awaits!"',req:'2+ Secrets / Path'},
  {id:4,n:'Soulbound',cap:'"Always with you"',req:'Trusted Bond+'},
  {id:5,n:'Celestial',cap:'"Starlight synced"',req:'Asc R1+ / Res R2+'}
];

const ID_FX = [
  {id:0,n:'None',req:'Always',d:'Clean face without extra particles'},
  {id:1,n:'Sparkles',req:'Always',d:'Gentle floating corner star glints'},
  {id:2,n:'Snow Dust',req:'Always',d:'Cozy drifting winter snow motes'},
  {id:3,n:'Fireflies',req:'2+ Secrets / Path',d:'Glowing meadow fireflies along floor'},
  {id:4,n:'Pulse Ticks',req:'1+ Boss / Champion',d:'Side rhythm bars pulsing on beat'},
  {id:5,n:'Celestial Aura',req:'Asc R2+ / Res R2+',d:'Twin orbiting starlight sparks'}
];

const ID_FAVS = ['Auto Mix','Reading Book','Coffee Break','Party Confetti','Ocean Wave','Shooting Stars','Retro Game','Penguin Winter'];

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

const WEVT_RARS = ['Common','Uncommon','Rare','Epic','Legendary'];
const WORLD_EVENTS_META = [
  {id:0,a:0,n:'Firefly Gathering',cat:'Environmental',rar:0,dur:60,xp:20,cond:'Always eligible'},
  {id:1,a:0,n:'Petal Bloom',cat:'Rare Visual',rar:1,dur:60,xp:30,cond:'Story Ch.1 or Guardian/Dreamer'},
  {id:2,a:0,n:'Meadow Duo Visit',cat:'Encounter',rar:2,dur:75,xp:40,cond:'Trusted Bond (Lv3+)'},
  {id:3,a:1,n:'Polar Aurora Wave',cat:'Environmental',rar:0,dur:60,xp:25,cond:'Glacier unlocked'},
  {id:4,a:1,n:'Penguin Parade',cat:'Encounter',rar:1,dur:60,xp:35,cond:'Glacier visited or Playful'},
  {id:5,a:1,n:'Frozen Relic Glint',cat:'Discovery',rar:3,dur:90,xp:55,cond:'Explorer Path or 2+ Secrets'},
  {id:6,a:2,n:'Mystic Lantern',cat:'Story',rar:1,dur:60,xp:30,cond:'Story Ch.3 unlocked'},
  {id:7,a:2,n:'Forest Owl Choir',cat:'Encounter',rar:2,dur:75,xp:45,cond:'Dreamer/Guardian or 3+ Secrets'},
  {id:8,a:2,n:'Hidden Grove Trail',cat:'Discovery',rar:3,dur:90,xp:55,cond:'Explorer Path or Ascension R1+'},
  {id:9,a:3,n:'Neon Laser Show',cat:'Rare Visual',rar:1,dur:60,xp:30,cond:'Neon DJ Plaza unlocked'},
  {id:10,a:3,n:'Rhythm Overdrive',cat:'Celebration',rar:2,dur:75,xp:45,cond:'Champion Path or 1+ Boss'},
  {id:11,a:3,n:'Bass Encore Drop',cat:'Evolution',rar:3,dur:90,xp:60,cond:'Ascension R2+ or 3+ Cups'},
  {id:12,a:4,n:'Meteor Shower',cat:'Environmental',rar:2,dur:75,xp:40,cond:'Starlight Peak unlocked'},
  {id:13,a:4,n:'Twin Constellation',cat:'Bond',rar:3,dur:90,xp:65,cond:'Bond Resonance R2+'},
  {id:14,a:4,n:'Celestial Convergence',cat:'Celebration',rar:4,dur:120,xp:100,cond:'Ascension R3+ & Resonance R3+'}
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
  {id:13,n:'Starlight Tome',cat:'Story',rar:4,xp:75,cond:'Unlock Story Chapter 5 (Starlight Legacy)',d:'Chronicle preserving your entire Living Legacy.'},
  {id:14,n:'Ascension Core',cat:'Legacy',rar:3,xp:55,cond:'Reach Evolution Ascension Rank 2 (Overclock)',d:'Resonant core pulsing with ascended energy.'},
  {id:15,n:'Path Crest',cat:'Legacy',rar:2,xp:45,cond:'Attune any Evolution Path (Guardian/Explorer/Champion/Dreamer)',d:'Dynamic crest reflecting your active Evolution Path.'},
  {id:16,n:'Resonance Gem',cat:'Legacy',rar:3,xp:65,cond:'Reach Bond Resonance Inseparable (R3) or Celestial Harmony',d:'Crystalline echo forged by inseparable companionship.'},
  {id:17,n:'Eternal Relic',cat:'Story',rar:4,xp:100,cond:'Reach Celestial/Eternal Ascension + Eternal Resonance',d:'Mythic emblem honoring a bond beyond all limits.'}
];

const ASC_RANKS = [
  {r:1,n:'Awakened Form',t:'ASC1',lvl:12,m:2,xp:60,rew:'Unlocks Evolution Paths + Star Halo'},
  {r:2,n:'Overclock Form',t:'ASC2',lvl:15,m:4,xp:80,rew:'Overclock Sparkle + Ascension Core'},
  {r:3,n:'Transcendent Form',t:'ASC3',lvl:18,m:6,xp:110,rew:'Twin-Orbital Crown + World Aura'},
  {r:4,n:'Celestial Form',t:'ASC4',lvl:22,m:8,xp:140,rew:'Constellation Ring + Rare Emotes'},
  {r:5,n:'Eternal Form',t:'ASC5',lvl:26,m:10,xp:200,rew:'Eternal Crest + Beyond Limits Aura'}
];
const EVO_PATHS = [
  {id:1,n:'Guardian',f:'World & Companionship',p:'Shield Aura + Warm Greetings'},
  {id:2,n:'Explorer',f:'Secrets & Discovery',p:'Compass Spark + Secret Hints'},
  {id:3,n:'Champion',f:'Arcade, Cups & Bosses',p:'Victory Wings + Arena Hype'},
  {id:4,n:'Dreamer',f:'Personality & Emotes',p:'Astral Moon + Rare Captions'}
];
const ASC_MILESTONES = [
  'Elite Bot (Lvl 10+)','Level 15+','Level 20+','All 3 Bosses','All 5 World Secrets',
  '3+ Arcade Cups','20+ Mastery Tiers','2+ Platinum Badges','10+ Exhibits & Ch.5','2+ Ghost Wins'
];
const RES_RANKS = [
  {r:1,n:'Harmonic Link',t:'R1',src:3,xp:45,p:'Harmonic pulse & warm bond echo'},
  {r:2,n:'Synchronized',t:'R2',src:6,xp:60,p:'Pathfinder bond resonance active'},
  {r:3,n:'Inseparable',t:'R3',src:9,xp:80,p:'Unlocks Resonance Gem exhibit'},
  {r:4,n:'Eternal Connection',t:'R4',src:12,xp:100,p:'Eternal bond aura & world chime'},
  {r:5,n:'Beyond Limits',t:'R5',src:14,xp:140,p:'True Beyond Limits soulmate aura'}
];
const RES_SOURCES = [
  'Legendary Bond','5+ Games Tried','10+ Games/Tools','3+ World Secrets','All 5 World Secrets',
  'All 3 Bosses','2+ Arcade Cups','Secret Vault','25+ Mastery Tiers','2+ Platinums',
  'Story Ch.5','12+ Exhibits','Ascension R1+','Ascension R3+','3+ Returns','Rare / Quality Bond'
];
const SYNERGIES = [
  {id:0,n:'Soulbound Awakening',c:'Awakened Form + Legendary Bond',r:'Soulbound home greeting & halo',xp:50},
  {id:1,n:'Pathfinder Resonance',c:'Any Evolution Path + Synchronized R2',r:'Path-tuned World & Bond reaction',xp:65},
  {id:2,n:'Celestial Harmony',c:'Transcendent R3 + Inseparable R3',r:'Rare celebration + Resonance Gem',xp:90},
  {id:3,n:'Beyond All Limits',c:'Eternal Form R5 + Beyond Limits R5',r:'Ultimate Beyond Limits Crown Aura',xp:150}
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
  evo: null,
  life: null,
  wevt: null,
  wevtFilter: 'all',
  diag: null,
  desk: null,
  backup: null,
  sig: {},
  animCards: [],
  animDom: [],
  animObs: null,
  bakLocalRaw: null,
  bakLocalValid: false,
  bakPollId: null,
  animCat: 'All',
  arcadeTab: '1p',
  studioTab: 'pre',
  exprCat: 'All',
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
  ctx.imageSmoothingEnabled = false;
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

function drawAmbientFxOverlay(ctx, fxId, t, col){
  if (!fxId) return;
  ctx.fillStyle = col;
  if (fxId === 1) { // Sparkles
    if (Math.floor(t * 3.2) & 1) {
      ctx.fillRect(6, 26, 3, 1); ctx.fillRect(7, 25, 1, 3);
      ctx.fillRect(118, 38, 3, 1); ctx.fillRect(119, 37, 1, 3);
    } else {
      ctx.fillRect(10, 42, 1.5, 1.5); ctx.fillRect(118, 22, 1.5, 1.5);
    }
  } else if (fxId === 2) { // Snow Dust
    for (let i = 0; i < 5; i++) {
      const sx = (12 + i * 26 + Math.sin(t * 1.5 + i) * 4 + 128) % 128;
      const sy = 10 + ((t * (14 + i * 2) + i * 13) % 50);
      ctx.fillRect(sx, sy, 1.4, 1.4);
    }
  } else if (fxId === 3) { // Fireflies
    for (let i = 0; i < 3; i++) {
      const fxX = i === 0 ? 10 : (i === 1 ? 117 : 64);
      const fxY = 48 + Math.sin(t * 2.2 + i * 2.1) * 5;
      fillCircle(ctx, fxX, fxY, 1.4, '#4df2b2');
    }
  } else if (fxId === 4) { // Pulse Ticks
    const bar = 3 + Math.abs(Math.sin(t * 4.5)) * 6;
    ctx.fillRect(2, 54 - bar, 2, bar);
    ctx.fillRect(124, 54 - bar, 2, bar);
  } else if (fxId === 5) { // Celestial Aura
    const ox = 64 + Math.cos(t * 1.8) * 54;
    const oy = 32 + Math.sin(t * 1.8) * 22;
    fillCircle(ctx, ox, oy, 1.5, '#b8a0ff');
    fillCircle(ctx, 128 - ox, 64 - oy, 1.5, '#35f3ff');
  }
}

function drawExprAuraOverlay(ctx, auraId, t, col){
  if (!auraId) return;
  const blink = (Math.floor(t * 3) & 1) === 0;
  ctx.fillStyle = col;
  if (auraId === 1 && blink) {
    ctx.fillRect(112, 12, 5, 1); ctx.fillRect(114, 10, 1, 5);
  } else if (auraId === 2 && blink) {
    fillCircle(ctx, 16, 44, 1.5, '#ff7c98'); fillCircle(ctx, 111, 44, 1.5, '#ff7c98');
  } else if (auraId === 3) {
    const dy = blink ? 0 : -1.5;
    fillCircle(ctx, 12, 18 + dy, 2, '#ff7c98'); fillCircle(ctx, 115, 18 - dy, 2, '#ff7c98');
  } else if (auraId === 4) {
    ctx.fillStyle = '#b8a0ff'; ctx.fillRect(54, 3, 20, 1.5);
    if (blink) { ctx.fillRect(50, 4, 2, 1.5); ctx.fillRect(76, 4, 2, 1.5); }
  } else if (auraId === 5) {
    ctx.fillStyle = '#ffbe55'; ctx.fillRect(52, 2, 24, 1.5); fillCircle(ctx, 64, 1.5, 1.5, '#ffbe55');
    if (blink) { fillCircle(ctx, 48, 4, 1.2, '#35f3ff'); fillCircle(ctx, 80, 4, 1.2, '#35f3ff'); }
  }
}

// Faithful iconic DeskBuddy face (matches user's reference OLED eyes + eyes.h emotions!)
function drawDeskBuddyFace(ctx, emoId, eyeStyle, accId, thmId, evoStg, t, animate, fxId, auraId){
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
  drawAmbientFxOverlay(ctx, fxId || 0, t, col);
  drawExprAuraOverlay(ctx, auraId || 0, t, col);
}

// Authentic 128x64 Cute Scene Renderer (Faithful to eyes.h — ALL 28 scenes animated with DeskBuddy face + props!)
function drawCuteScene(ctx, id, t, thmId){
  clearOled(ctx);
  const col = getPxColor(thmId || 0);
  const bg  = '#040a10';
  ctx.save();
  ctx.lineCap = 'round';
  ctx.lineJoin = 'round';

  // Scene-specific lively eye parameters matching firmware eyes.h lines 225-322
  let r = 15, pr = 9.5, lx = -2, ly = 0, topLid = 0, botLid = 0, brow = 0, by = -2, sx = 0;
  let mCurve = 0.85, mW = 7, mOpen = 0;
  const beat = Math.abs(Math.sin(t * 8.5));
  if (id === 1) { const sc = (t * 1.2) % 2; r = 14.5; lx = sc < 1.6 ? (-4 + sc * 5) : (4 - (sc - 1.6) * 20); ly = 3.5; by = -5.5; }
  else if (id === 2) { const rep = Math.sin(t * 7.5); lx = 0; ly = -1.5; topLid = rep > 0.3 ? 0.34 : 0.12; brow = 0.55; by = -4 - rep * 2.5; mCurve = rep > 0.3 ? -0.35 : 0.6; }
  else if (id === 3) { lx = -2.5; ly = 1.5; botLid = 0.25; by = -4.5 + Math.sin(t * 3); }
  else if (id === 4 || id === 18) { lx = Math.sin(t * 4.2) * 4.5; ly = -2; botLid = 0.22; by = -3 - beat * 3.5; sx = Math.sin(t * 4.2) * 2.4; }
  else if (id === 5) { topLid = 0.85; by = 2 + Math.sin(t * 1.5) * 2; mCurve = 0.2; mW = 4; }
  else if (id === 6) { lx = Math.sin(t * 9) * 5; ly = 2.5; topLid = 0.22; brow = 0.4; by = -5.5; }
  else if (id === 7) { r = 14; pr = 8.5; lx = Math.sin(t * 6) * 4; topLid = 0.15; by = -2; }
  else if (id === 8) { r = 14.5; lx = 0; ly = -2 - Math.abs(Math.sin(t * 5)) * 3; by = 1.5; }
  else if (id === 9) { lx = -2; ly = 3; botLid = 0.2; by = -4.5 + Math.abs(Math.sin(t * 11)) * 1.5; }
  else if (id === 10) { lx = 3; ly = -1.5; by = 1.5; }
  else if (id === 11) { r = 16; by = 1 + Math.sin(t * 3) * 1.5; }
  else if (id === 12) { r = 16; pr = 10; lx = Math.cos(t * 2) * 4.5; ly = -3; by = 2; }
  else if (id === 13) { const p = Math.pow(0.5 + 0.5 * Math.sin(t * 7), 4); r = 14.5 + p * 2; botLid = 0.25; by = -4; }
  else if (id === 14) { topLid = 0.88; by = Math.sin(t * 2.2) * 3.5 - 2; mCurve = 0.65; mW = 6; }
  else if (id === 15) { botLid = 0.22; by = 2 - Math.abs(Math.sin(t * 8)) * 3.5; }
  else if (id === 16) { pr = 8; lx = 4; ly = -1; by = Math.sin(t * 4) * 3; mOpen = 1; mW = 4; }
  else if (id === 17) { botLid = 0.25; by = -5; }
  else if (id >= 19) { r = 14.5; pr = 9; lx = Math.sin(t * 3.2) * 3.5; ly = 1; by = -4.5 + Math.sin(t * 6) * 1.2; }

  const lcx = Math.round(32 + sx), rcx = Math.round(96 + sx), ecy = Math.round(24 + by);
  const blink = (topLid < 0.80) && ((t % 3.8) > 3.66);

  function drawSceneEye(cx, isR){
    if (topLid >= 0.92 || blink) {
      ctx.strokeStyle = col; ctx.lineWidth = 2;
      ctx.beginPath(); ctx.arc(cx, ecy + 1, r - 4, Math.PI * 0.15, Math.PI * 0.85); ctx.stroke();
      return;
    }
    fillCircle(ctx, cx, ecy, r, col);
    fillCircle(ctx, cx + lx * 0.65, ecy + ly * 0.65, pr, bg);
    ctx.fillStyle = col;
    ctx.fillRect(Math.round(cx + lx * 0.65 - 3), Math.round(ecy + ly * 0.65 - 4), 3, 3);
    if (topLid > 0.05 || brow > 0.05) {
      const cutY = ecy - r + topLid * r * 1.8;
      ctx.fillStyle = bg;
      ctx.beginPath();
      if (brow > 0.1) {
        const s = brow * 7;
        ctx.moveTo(cx - r - 2, ecy - r - 2); ctx.lineTo(cx + r + 2, ecy - r - 2);
        ctx.lineTo(cx + r + 2, cutY + (isR ? -s * 0.4 : s * 0.6));
        ctx.lineTo(cx - r - 2, cutY + (isR ? s * 0.6 : -s * 0.4));
      } else {
        ctx.rect(cx - r - 2, ecy - r - 2, r * 2 + 4, Math.max(0, cutY - (ecy - r - 2)));
      }
      ctx.closePath(); ctx.fill();
    }
    if (botLid > 0.08) {
      fillCircle(ctx, cx, ecy + r + 11 - botLid * 20, r + 2, bg);
    }
  }

  function drawShades(){
    ctx.fillStyle = bg;
    ctx.fillRect(lcx - 19, ecy - 10, 38, 18); ctx.fillRect(rcx - 19, ecy - 10, 38, 18);
    ctx.fillStyle = col;
    ctx.fillRect(lcx - 18, ecy - 9, 36, 16); ctx.fillRect(rcx - 18, ecy - 9, 36, 16);
    ctx.fillRect(lcx + 18, ecy - 6, (rcx - 18) - (lcx + 18), 3);
    ctx.fillStyle = bg;
    ctx.fillRect(lcx - 15, ecy - 6, 30, 10); ctx.fillRect(rcx - 15, ecy - 6, 30, 10);
    const gl = ((t * 24) % 34) - 14;
    ctx.strokeStyle = col; ctx.lineWidth = 2;
    if (gl >= -12 && gl <= 10) {
      [lcx, rcx].forEach(c => { ctx.beginPath(); ctx.moveTo(c + gl, ecy - 5); ctx.lineTo(c + gl - 5, ecy + 4); ctx.stroke(); });
    }
  }

  // 1. Draw DeskBuddy's iconic eyes
  drawSceneEye(lcx, false);
  drawSceneEye(rcx, true);

  // 2. Draw mouth (skip ONLY where bottom prop occupies mouth area, matching eyes.h line 364!)
  const hideMouth = (id === 1 || id === 3 || id === 6 || id === 9 || id === 13 || id === 17 || id === 18);
  if (!hideMouth) {
    const mx = Math.round(64 + sx), my = Math.round((id >= 19 ? 41 : 45) + by * 0.55);
    ctx.strokeStyle = col; ctx.lineWidth = 2;
    ctx.beginPath();
    if (mOpen) ctx.arc(mx, my + 2, mW, 0, Math.PI * 2);
    else if (mCurve < 0) ctx.arc(mx, my + 7, mW, Math.PI * 1.15, Math.PI * 1.85);
    else ctx.arc(mx, my - 1, mW, Math.PI * 0.18, Math.PI * 0.82);
    ctx.stroke();
  }

  // 3. ALWAYS reset fillStyle & strokeStyle to theme pixel color before drawing scene props!
  ctx.fillStyle = col; ctx.strokeStyle = col; ctx.lineWidth = 1.5;

  switch (id) {
    case 1: { // Reading Book + animated turning page
      ctx.fillStyle = bg; ctx.fillRect(36, 42, 56, 20);
      ctx.strokeStyle = col; ctx.beginPath();
      ctx.moveTo(38, 42); ctx.lineTo(64, 46); ctx.lineTo(90, 42); ctx.lineTo(90, 59); ctx.lineTo(64, 62); ctx.lineTo(38, 59); ctx.closePath();
      ctx.moveTo(64, 46); ctx.lineTo(64, 62);
      for (let i = 0; i < 3; i++) { ctx.moveTo(43, 47 + i * 4); ctx.lineTo(59, 49 + i * 4); ctx.moveTo(69, 49 + i * 4); ctx.lineTo(85, 47 + i * 4); }
      const fl = (t * 0.62) % 1;
      if (fl > 0.72) {
        const f = (fl - 0.72) / 0.28, px = 90 - f * 52, py = 42 - Math.sin(f * Math.PI) * 8;
        ctx.moveTo(64, 46); ctx.lineTo(px, py); ctx.lineTo(px, py + 14); ctx.lineTo(64, 62);
      }
      ctx.stroke(); break;
    }
    case 2: { // Workout Mode — pumping dual dumbbells + sweat drop!
      const y = Math.round(48 - Math.sin(t * 7.5) * 6);
      ctx.fillStyle = col;
      ctx.fillRect(4, y - 4, 4, 11); ctx.fillRect(8, y, 8, 3); ctx.fillRect(16, y - 4, 4, 11);
      ctx.fillRect(108, y - 4, 4, 11); ctx.fillRect(112, y, 8, 3); ctx.fillRect(120, y - 4, 4, 11);
      const sy = 5 + Math.floor((t * 6) % 6);
      ctx.fillRect(63, sy, 3, 3); break;
    }
    case 3: { // Coffee Break — mug + 3 animated rising wavy steam trails!
      ctx.fillStyle = bg; ctx.fillRect(53, 45, 22, 16);
      ctx.strokeStyle = col; ctx.strokeRect(54, 46, 18, 15);
      ctx.beginPath(); ctx.arc(73, 53, 4, -Math.PI * 0.5, Math.PI * 0.5); ctx.stroke();
      ctx.fillStyle = col;
      for (let s = 0; s < 3; s++) for (let k = 0; k < 6; k++)
        ctx.fillRect(Math.round(58 + s * 5 + Math.sin(t * 6 + k * 0.8 + s) * 1.6), 44 - k, 1.5, 1.5);
      break;
    }
    case 4: { // Music Vibe — twin rising musical notes!
      ctx.fillStyle = col; ctx.strokeStyle = col;
      for (let i = 0; i < 2; i++) {
        const p = (t * 0.9 + i * 0.5) % 1;
        const nx = (i === 0 ? 58 : 68) + Math.sin(p * 6.28) * 4, ny = 36 - p * 26;
        fillCircle(ctx, nx, ny, 2.5, col);
        ctx.beginPath(); ctx.moveTo(nx + 2, ny); ctx.lineTo(nx + 2, ny - 8); ctx.lineTo(nx + 6, ny - 5); ctx.stroke();
      }
      break;
    }
    case 5: { // Night Sleep — crescent moon + twinkling star + drifting zZ!
      fillCircle(ctx, 13, 11, 5.5, col); fillCircle(ctx, 15.5, 9.5, 4.5, bg);
      ctx.fillStyle = col;
      ctx.fillRect(Math.floor(t * 2.5) % 2 ? 64 : 58, 6, 2, 2);
      const p1 = (t * 0.7) % 1, p2 = (t * 0.7 + 0.5) % 1;
      ctx.font = 'bold 9px monospace';
      ctx.fillText('z', 110 + Math.sin(p1 * 6.28) * 2, 20 - p1 * 10);
      ctx.fillText('Z', 59 + Math.cos(p2 * 6.28) * 2, 22 - p2 * 12);
      break;
    }
    case 6: { // Gamer Mode — pixel gamepad + live mashing A/B buttons!
      ctx.fillStyle = bg; ctx.fillRect(42, 44, 44, 18);
      ctx.strokeStyle = col; ctx.strokeRect(42, 44, 44, 18);
      ctx.fillStyle = col;
      ctx.fillRect(48, 51, 7, 3); ctx.fillRect(50, 49, 3, 7);
      const m = Math.floor(t * 8) % 2 === 0;
      if (m) fillCircle(ctx, 74, 54, 2.4, col); else strokeCircle(ctx, 74, 54, 2.4, col);
      if (!m) fillCircle(ctx, 80, 50, 2.4, col); else strokeCircle(ctx, 80, 50, 2.4, col);
      break;
    }
    case 7: { // Hacker Code — nerd glasses + falling binary 0/1 rain!
      ctx.strokeStyle = col; ctx.lineWidth = 1.6;
      ctx.strokeRect(lcx - 17, ecy - 12, 34, 24); ctx.strokeRect(rcx - 17, ecy - 12, 34, 24);
      ctx.beginPath(); ctx.moveTo(lcx + 17, ecy - 2); ctx.lineTo(rcx - 17, ecy - 2); ctx.stroke();
      ctx.fillStyle = col; ctx.font = 'bold 8px monospace';
      for (let c = 0; c < 2; c++) {
        const x = c === 0 ? 2 : 120, y = Math.floor((t * 18 + c * 28) % 60) + 6;
        ctx.fillText(Math.floor(t * 6 + c) % 2 ? '1' : '0', x, y);
        ctx.fillText(Math.floor(t * 5 + c) % 2 ? '0' : '1', x, ((y + 24) % 58) + 6);
      }
      break;
    }
    case 8: { // Chef Flipping — puffy toque hat + tossing pancake!
      fillCircle(ctx, 57, 7, 4.5, col); fillCircle(ctx, 64, 5, 5.5, col); fillCircle(ctx, 71, 7, 4.5, col);
      ctx.fillStyle = col; ctx.fillRect(55, 8, 18, 5);
      ctx.fillStyle = bg; ctx.fillRect(55, 10, 18, 1.5);
      ctx.fillStyle = col;
      const py = 54 - Math.sin(((t * 1.4) % 1) * Math.PI) * 14;
      ctx.fillRect(50, 56, 22, 4);
      ctx.beginPath(); ctx.moveTo(72, 57); ctx.lineTo(84, 53); ctx.stroke();
      ctx.fillRect(55, Math.round(py), 12, 2.5);
      break;
    }
    case 9: { // Pizza Time — chomping mouth + bobbing pizza slice!
      const ch = Math.abs(Math.sin(t * 11)) * 4;
      fillCircle(ctx, 64, 49, 5, col);
      ctx.fillStyle = bg; ctx.fillRect(58, 43, 13, 5 + (4 - ch));
      const py = Math.round(46 - ch);
      ctx.strokeStyle = col; ctx.beginPath();
      ctx.moveTo(78, py + 12); ctx.lineTo(86, py); ctx.lineTo(94, py + 12); ctx.closePath();
      ctx.moveTo(79, py + 10); ctx.lineTo(93, py + 10); ctx.stroke();
      fillCircle(ctx, 86, py + 6, 1.5, col);
      break;
    }
    case 10: { // Rainy Cozy — cute umbrella + 8 animated diagonal raindrops!
      fillCircle(ctx, 64, 11, 9, col);
      ctx.fillStyle = bg; ctx.fillRect(54, 11, 21, 10);
      ctx.strokeStyle = col; ctx.beginPath();
      ctx.moveTo(64, 11); ctx.lineTo(64, 21); ctx.lineTo(62, 21);
      for (let i = 0; i < 8; i++) {
        const rx = (i * 17 + t * 28) % 128, ry = (i * 11 + t * 55) % 64;
        ctx.moveTo(rx, ry); ctx.lineTo(rx - 2, ry + 5);
      }
      ctx.stroke(); break;
    }
    case 11: { // Sunny Beach — sunglasses with animated glare + spinning 6-ray sun!
      drawShades();
      fillCircle(ctx, 64, 7, 3.2, col);
      ctx.strokeStyle = col; ctx.lineWidth = 1.4;
      const a0 = t * 2.2;
      ctx.beginPath();
      for (let i = 0; i < 6; i++) {
        const a = a0 + i * 1.047;
        ctx.moveTo(64 + Math.cos(a) * 5, 7 + Math.sin(a) * 5);
        ctx.lineTo(64 + Math.cos(a) * 7.5, 7 + Math.sin(a) * 7.5);
      }
      ctx.stroke(); break;
    }
    case 12: { // Space Rocket — streaking pixel rocket + twinkling stars!
      const rx = ((t * 42) % 148) - 12, ry = 7 + Math.sin(rx * 0.08) * 2;
      ctx.fillStyle = col;
      ctx.fillRect(Math.round(rx), Math.round(ry), 8, 3);
      ctx.fillRect(Math.round(rx + 8), Math.round(ry + 1), 2, 1.5);
      ctx.fillRect(Math.round(rx - 5), Math.round(ry + 1), 4, 1.5);
      const tw = Math.floor(t * 4) % 2 === 0;
      ctx.fillRect(tw ? 14 : 64, tw ? 6 : 5, 2, 2);
      ctx.fillRect(tw ? 115 : 10, 55, 2, 2);
      break;
    }
    case 13: { // Heartbeat Love — pulsing heart + floating mini hearts!
      const hb = Math.pow(0.5 + 0.5 * Math.sin(t * 7), 3) > 0.45 ? 6 : 4;
      fillCircle(ctx, 64 - hb / 2, 49, hb / 2 + 1, col);
      fillCircle(ctx, 64 + hb / 2, 49, hb / 2 + 1, col);
      ctx.fillStyle = col; ctx.beginPath();
      ctx.moveTo(64 - hb - 1, 50); ctx.lineTo(64 + hb + 1, 50); ctx.lineTo(64, 52 + hb + 2); ctx.closePath(); ctx.fill();
      for (let i = 0; i < 2; i++) {
        const p = (t * 1.1 + i * 0.5) % 1;
        fillCircle(ctx, 64 + Math.sin(p * 6.28 + i) * 5, 22 - p * 16, 2, col);
      }
      break;
    }
    case 14: { // Zen Meditate — expanding peaceful aura rings!
      const r1 = 6 + ((t * 16) % 26), r2 = 6 + ((t * 16 + 13) % 26);
      strokeCircle(ctx, 64, 32, r1, col); strokeCircle(ctx, 64, 32, r2, col);
      break;
    }
    case 15: { // Party Confetti — party hat (unclipped!) + 10 falling confetti sparks!
      ctx.fillStyle = col; ctx.beginPath();
      ctx.moveTo(64, 2); ctx.lineTo(56, 13); ctx.lineTo(72, 13); ctx.closePath(); ctx.fill();
      ctx.fillStyle = bg; ctx.fillRect(59, 9, 10, 1.5);
      ctx.fillStyle = col;
      for (let i = 0; i < 10; i++) {
        const cx = ((i * 13 + Math.sin(t * 4 + i) * 6) + 128) % 128;
        const cy = (i * 9 + t * 28) % 64;
        ctx.fillRect(Math.round(cx), Math.round(cy), 2, 2);
      }
      break;
    }
    case 16: { // Spooky Ghost — bobbing pixel ghost in center!
      const gy = Math.round(46 + Math.sin(t * 6) * 3);
      fillCircle(ctx, 64, gy, 6, col);
      ctx.fillStyle = col; ctx.fillRect(58, gy, 13, 8);
      ctx.fillStyle = bg;
      ctx.fillRect(61, gy - 1, 2, 2); ctx.fillRect(65, gy - 1, 2, 2);
      ctx.fillRect(60, gy + 6, 2, 2); ctx.fillRect(64, gy + 6, 2, 2); ctx.fillRect(68, gy + 6, 2, 2);
      break;
    }
    case 17: { // Power Charge — animated cycling battery meter!
      ctx.strokeStyle = col; ctx.strokeRect(46, 46, 32, 14);
      ctx.fillStyle = col; ctx.fillRect(78, 50, 3, 6);
      const bars = Math.floor(t * 2.8) % 5;
      for (let i = 0; i < bars; i++) ctx.fillRect(49 + i * 7, 49, 5, 8);
      break;
    }
    case 18: { // DJ Party — shades + full DJ headphones (headband + earcups) + 14-bar bouncing EQ!
      drawShades();
      ctx.strokeStyle = col; ctx.lineWidth = 1.6;
      ctx.beginPath(); ctx.moveTo(3, ecy - 10); ctx.lineTo(14, 2); ctx.lineTo(114, 2); ctx.lineTo(125, ecy - 10); ctx.stroke();
      ctx.fillStyle = col;
      ctx.fillRect(0, ecy - 10, 6, 20); ctx.fillRect(122, ecy - 10, 6, 20);
      for (let i = 0; i < 14; i++) {
        const h = Math.round(2 + Math.abs(Math.sin(t * 9 + i * 0.7)) * 12);
        ctx.fillRect(10 + i * 8, 63 - h, 5, h);
      }
      break;
    }
    case 19: { // Vinyl Scratch — dual spinning turntables + moving crossfader!
      const a = t * 6.5;
      [26, 102].forEach((vx, d) => {
        fillCircle(ctx, vx, 53, 10, bg);
        strokeCircle(ctx, vx, 53, 10, col); strokeCircle(ctx, vx, 53, 6, col); fillCircle(ctx, vx, 53, 2, col);
        const ang = d === 0 ? a : -a * 1.15;
        ctx.strokeStyle = col; ctx.beginPath(); ctx.moveTo(vx, 53); ctx.lineTo(vx + Math.cos(ang) * 9, 53 + Math.sin(ang) * 9); ctx.stroke();
      });
      ctx.strokeStyle = col; ctx.strokeRect(46, 48, 36, 12);
      ctx.beginPath(); ctx.moveTo(50, 54); ctx.lineTo(78, 54); ctx.stroke();
      ctx.fillStyle = col; ctx.fillRect(Math.round(62 + Math.sin(t * 6) * 10), 50, 5, 8);
      break;
    }
    case 20: { // Equalizer Wave — mirrored flowing DJ audio spectrum!
      ctx.fillStyle = col;
      for (let x = 4; x < 124; x += 4) {
        const env = Math.sin(((x - 4) * Math.PI) / 120);
        const w = Math.abs(Math.sin(t * 8 + x * 0.11) * Math.cos(t * 4.4 - x * 0.05));
        const h = Math.round(2 + env * w * 16);
        ctx.fillRect(x, 62 - h, 3, h);
      }
      break;
    }
    case 21: { // Laser Pulse — dual sweeping concert laser beams + floor ring!
      ctx.strokeStyle = col; ctx.lineWidth = 1.2;
      ctx.beginPath();
      for (let i = 0; i < 3; i++) {
        const txL = Math.max(2, Math.min(125, 20 + Math.sin(t * 4.5 + i * 0.9) * 38));
        const txR = Math.max(2, Math.min(125, 108 + Math.cos(t * 5 + i * 0.8) * 38));
        ctx.moveTo(6, 0); ctx.lineTo(txL, 63); ctx.moveTo(121, 0); ctx.lineTo(txR, 63);
      }
      ctx.stroke();
      strokeCircle(ctx, 64, 56, 2 + Math.abs(Math.sin(t * 11)) * 4.5, col);
      break;
    }
    case 22: { // Cassette Spin — bottom cassette deck + twin spinning spoke reels!
      ctx.fillStyle = bg; ctx.fillRect(34, 44, 60, 19);
      ctx.strokeStyle = col; ctx.strokeRect(34, 44, 60, 19); ctx.strokeRect(44, 48, 40, 9);
      const a = t * 7;
      [51, 77].forEach(rx => {
        strokeCircle(ctx, rx, 52, 3.2, col);
        ctx.beginPath(); ctx.moveTo(rx, 52); ctx.lineTo(rx + Math.cos(a) * 3.2, 52 + Math.sin(a) * 3.2); ctx.stroke();
      });
      ctx.beginPath(); ctx.moveTo(55, 52); ctx.lineTo(73, 52); ctx.stroke();
      break;
    }
    case 23: { // Retro Scope — bottom CRT oscilloscope + live modulated sine wave!
      ctx.fillStyle = bg; ctx.fillRect(16, 45, 96, 18);
      ctx.strokeStyle = col; ctx.strokeRect(16, 45, 96, 18);
      ctx.beginPath();
      for (let x = 19; x < 109; x += 2) {
        const y = 54 + Math.sin((x - 19) * 0.14 + t * 9) * 5.5 * Math.cos(t * 3 + (x - 19) * 0.03);
        x === 19 ? ctx.moveTo(x, y) : ctx.lineTo(x, y);
      }
      ctx.stroke(); break;
    }
    case 24: { // Dancing Robot — mini groove-dancing robot figure at bottom!
      const rx = Math.round(64 + Math.sin(t * 9) * 6);
      const ry = Math.round(49 - Math.abs(Math.sin(t * 18)) * 3);
      ctx.fillStyle = col; ctx.fillRect(rx - 6, ry - 4, 13, 9);
      ctx.fillStyle = bg; ctx.fillRect(rx - 3, ry - 1, 2, 2); ctx.fillRect(rx + 2, ry - 1, 2, 2);
      const arm = Math.sin(t * 18) * 4;
      ctx.strokeStyle = col; ctx.beginPath();
      ctx.moveTo(rx - 6, ry); ctx.lineTo(rx - 12, ry - 2 + arm);
      ctx.moveTo(rx + 6, ry); ctx.lineTo(rx + 12, ry - 2 - arm);
      ctx.moveTo(rx - 3, ry + 5); ctx.lineTo(rx - 5 + (arm > 0 ? 2 : 0), ry + 11);
      ctx.moveTo(rx + 3, ry + 5); ctx.lineTo(rx + 5 - (arm > 0 ? 2 : 0), ry + 11);
      ctx.stroke(); break;
    }
    case 25: { // Neon City — scrolling cyberpunk skyline cleanly framed below eyes + twinkling windows!
      const hs = [12, 16, 10, 15, 11, 18, 10, 14, 13, 16];
      const sh = (t * 14) % 14;
      for (let i = 0; i < 10; i++) {
        const bx = Math.round(i * 14 - sh), bh = hs[i], bTop = 64 - bh;
        ctx.fillStyle = bg; ctx.fillRect(bx, bTop, 12, bh);
        ctx.strokeStyle = col; ctx.strokeRect(bx, bTop, 12, bh);
        ctx.fillStyle = col;
        for (let wy = bTop + 3; wy < 61; wy += 4) {
          if ((Math.floor(t * 2.2) + i + wy) % 3 !== 0) ctx.fillRect(bx + 3, wy, 2, 2);
          if ((Math.floor(t * 1.9) + i * 2 + wy) % 3 !== 0) ctx.fillRect(bx + 7, wy, 2, 2);
        }
      }
      break;
    }
    case 26: { // Ocean Wave — rolling dual sine waves + bobbing pixel sailboat!
      ctx.strokeStyle = col; ctx.lineWidth = 1.6;
      ctx.beginPath();
      for (let x = 0; x < 128; x += 2) {
        const y1 = 53 + Math.sin(x * 0.09 + t * 5.5) * 3;
        x === 0 ? ctx.moveTo(x, y1) : ctx.lineTo(x, y1);
      }
      ctx.stroke();
      ctx.lineWidth = 1.1; ctx.beginPath();
      for (let x = 0; x < 128; x += 2) {
        const y2 = 58 + Math.sin(x * 0.11 - t * 7.2) * 2.5;
        x === 0 ? ctx.moveTo(x, y2) : ctx.lineTo(x, y2);
      }
      ctx.stroke();
      const bx = 56 + Math.sin(t * 2.2) * 14, by = 48 + Math.sin(bx * 0.09 + t * 5.5) * 2.5;
      ctx.fillStyle = col; ctx.beginPath(); ctx.moveTo(bx, by); ctx.lineTo(bx + 12, by); ctx.lineTo(bx + 6, by + 4); ctx.closePath(); ctx.fill();
      ctx.beginPath(); ctx.moveTo(bx + 6, by); ctx.lineTo(bx + 6, by - 8); ctx.lineTo(bx + 11, by - 2); ctx.closePath(); ctx.stroke();
      break;
    }
    case 27: { // Shooting Stars — 3 diagonal streaking stars + twinkling dust!
      ctx.strokeStyle = col; ctx.fillStyle = col;
      for (let i = 0; i < 3; i++) {
        const p = ((t * 62 + i * 47) % 150) - 10, sy = 4 + i * 22 + p / 6;
        if (sy < 62) {
          ctx.beginPath(); ctx.moveTo(p, sy); ctx.lineTo(p - 10, sy - 4); ctx.stroke();
          fillCircle(ctx, p, sy, 1.5, col);
        }
      }
      const tw = Math.floor(t * 4) % 2 === 0;
      ctx.fillRect(tw ? 14 : 34, tw ? 54 : 58, 2, 2);
      ctx.fillRect(tw ? 112 : 92, tw ? 52 : 56, 2, 2);
      break;
    }
    default: { // Retro Game (28) — classic chomping arcade Pac-Man eating glowing dots!
      const px = ((t * 42) % 136) - 8, py = 54;
      ctx.fillStyle = col;
      for (let dx = 8; dx < 124; dx += 12) { if (dx > px + 5) fillCircle(ctx, dx, py, 1.4, col); }
      fillCircle(ctx, px, py, 5.2, col);
      if (Math.floor(t * 7.5) % 2 === 0) {
        ctx.fillStyle = bg; ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px + 6, py - 4); ctx.lineTo(px + 6, py + 4); ctx.closePath(); ctx.fill();
      }
      break;
    }
  }
  ctx.restore();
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

// ===== HERO & GALLERY ON-DEMAND ANIMATION LOOP (0% CPU ON INACTIVE PAGES!) =====
let heroLastFrame = 0, animRafId = 0;
function needsAnimLoop(){
  if (document.hidden) return false;
  const pg = window.DB_ROUTER ? window.DB_ROUTER.page : 'device';
  return pg === 'character' || pg === 'animations' || !!S.modal;
}
function ensureAnimLoop(){
  if (!animRafId && needsAnimLoop()) animRafId = requestAnimationFrame(renderHeroCanvas);
}
function stopAnimLoop(){
  if (animRafId) { cancelAnimationFrame(animRafId); animRafId = 0; }
}
function renderHeroCanvas(ts){
  animRafId = 0;
  if (!needsAnimLoop()) return;
  animRafId = requestAnimationFrame(renderHeroCanvas);
  if (ts - heroLastFrame < 50) return; // Lean ~20 FPS client render
  heroLastFrame = ts;
  const pg = window.DB_ROUTER ? window.DB_ROUTER.page : 'device';
  const t = ts * 0.001;
  const st = S.status || {};
  const cu = S.custom || {};
  const p = S.preview;
  let thm = (p && p.thm !== undefined) ? p.thm : (cu.thm ?? st.thm ?? 0);

  if (pg === 'character') {
    const cv = $('heroCanvas');
    if (cv) {
      const ctx = cv.getContext('2d');
      let acc = (p && p.acc !== undefined) ? p.acc : (cu.acc ?? st.acc ?? 0);
      let eye = (p && p.eye !== undefined) ? p.eye : (cu.eye ?? st.eye ?? 0);
      let fx  = (p && p.fx  !== undefined) ? p.fx  : (cu.fx  ?? 0);
      let curExprDef = ID_EXPRS[cu.expr ?? 1] || ID_EXPRS[1];
      let aura = (p && p.aura !== undefined) ? p.aura : (curExprDef.aura || 0);
      let evoStg = st.evoStg ?? 0;

      if (p && p.kind === 'scene') {
        drawCuteScene(ctx, p.scene, t, thm);
      } else if (p && p.kind === 'ani') {
        drawAnimalScene(ctx, p.ani, t);
      } else if (p && p.kind === 'emo') {
        drawDeskBuddyFace(ctx, p.emo, eye, acc, thm, evoStg, t, true, fx, aura);
      } else if (p && p.kind === 'cust') {
        drawDeskBuddyFace(ctx, (p.emo !== undefined ? p.emo : (st.emo ?? 0)), eye, acc, thm, evoStg, t, true, fx, aura);
      } else {
        const mk = st.mainKind ?? 0;
        if (mk === 1 && st.scene > 0) drawCuteScene(ctx, st.scene, t, thm);
        else if (mk === 2) drawAnimalScene(ctx, st.ani ?? 0, t);
        else drawDeskBuddyFace(ctx, st.emo ?? 0, eye, acc, thm, evoStg, t, true, fx, aura);
      }
    }
  }

  // Animate visible Cute Scene & Animal thumbnails ONLY while Animation Gallery page is active
  // Throttled to ~15 FPS (66ms) to keep mobile browser taps & Apply buttons ultra-responsive!
  if (pg === 'animations' && S.animCards && S.animCards.length) {
    if (!S._lastGalDraw || (ts - S._lastGalDraw) >= 66) {
      S._lastGalDraw = ts;
      for (let i = 0; i < S.animCards.length; i++) {
        const ac = S.animCards[i];
        if (!ac.vis) continue;
        if (ac.kind === 'scene') drawCuteScene(ac.ctx, ac.id, t, thm);
        else if (ac.kind === 'ani') drawAnimalScene(ac.ctx, ac.id, t);
      }
    }
  }

  // Modal canvas if open
  if (S.modal) {
    const mc = $('gmCanvas');
    if (mc) drawGameThumb(mc.getContext('2d'), S.modal.kind, S.modal.id, t);
  }
}

// Expose authentic face renderer for Photo Booth sticker composition even when #character page is inactive
window.DB_DRAW_FACE = drawDeskBuddyFace;

// ===== PREVIEW vs APPLY ENGINE (SHARED CENTRALIZED ANIMATION APPLICATION) =====
window.setPreview = function(obj){
  S.preview = obj;
  if (obj && (obj.kind === 'emo' || obj.kind === 'scene' || obj.kind === 'ani')) {
    const id = obj[obj.kind];
    S.animSelected = ALL_ANIMS.find(x => x.kind === obj.kind && x.id === id) || null;
    updateAnimSelectionUi();
  }
  updatePreviewBanner();
  renderStudio();
  if (window.DB_ROUTER) window.DB_ROUTER.go('character');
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
  btn.disabled = !!S.preview.locked || !!S.animApplying;
  btn.textContent = S.animApplying ? 'Applying...' : (S.preview.locked ? ('Locked (' + S.preview.req + ')') : 'Apply to DeskBuddy');
  tag.textContent = 'LOCAL PREVIEW';
  tag.className = 'badge amber';
  if (sync) { sync.textContent = 'Preview Active'; sync.className = 'badge amber'; }
}

function updateAnimSelectionUi(){
  const lbl = $('animSelLabel'), btn = $('btnAnimApplyExt');
  if (lbl) lbl.textContent = S.animSelected ? ('Selected: ' + S.animSelected.n) : 'Select a card or click Apply';
  if (btn) {
    btn.disabled = !S.animSelected || !!S.animApplying;
    btn.textContent = S.animApplying ? 'Applying...' : (S.animSelected ? ('Apply "' + S.animSelected.n + '"') : 'Apply Selected');
  }
  if (S.animDom) {
    for (let i = 0; i < S.animDom.length; i++) {
      const it = S.animDom[i];
      const sel = !!(S.animSelected && S.animSelected.kind === it.kind && S.animSelected.id === it.id);
      it.card.classList.toggle('preview-card', sel);
    }
  }
}

// ===== SINGLE-FLIGHT SERIALIZED ESP32-C3 TRANSPORT QUEUE =====
// ESP32-C3 WebServer handles 1 client at a time: serializing all requests + giving user
// actions high priority eliminates socket collisions, TCP resets & random disconnects!
const _netQ = { hi: [], lo: [], busy: false, lastUserMs: 0 };
window.DB_ENQUEUE_REQ = function(taskFn, highPriority = false){
  return new Promise((resolve, reject) => {
    const job = { taskFn, resolve, reject };
    if (highPriority) { _netQ.lastUserMs = Date.now(); _netQ.hi.push(job); }
    else { _netQ.lo.push(job); }
    _drainNetQ();
  });
};
async function _drainNetQ(){
  if (_netQ.busy) return;
  _netQ.busy = true;
  try {
    while (_netQ.hi.length || _netQ.lo.length) {
      const job = _netQ.hi.length ? _netQ.hi.shift() : _netQ.lo.shift();
      try { job.resolve(await job.taskFn()); }
      catch (err) { job.reject(err); }
    }
  } finally { _netQ.busy = false; }
}
function markOnlineOk(){
  S.failStreak = 0;
  if (!S.online) {
    S.online = true;
    if ($('connDot')) $('connDot').className = 'brand-dot';
    if ($('navConnDot')) $('navConnDot').className = 'brand-dot';
    if ($('chipConn')) { $('chipConn').textContent = 'Connected'; $('chipConn').className = 'chip ok'; }
    updatePreviewBanner();
  }
}
async function fetchWithRetry(url, opt, timeoutMs = 7500, retries = 1){
  let lastErr = null;
  for (let attempt = 0; attempt <= retries; attempt++) {
    const ctrl = (typeof AbortController !== 'undefined') ? new AbortController() : null;
    const tid = ctrl ? setTimeout(() => ctrl.abort(), timeoutMs) : null;
    try {
      const r = await fetch(url, ctrl ? Object.assign({}, opt || {}, { signal: ctrl.signal }) : opt);
      markOnlineOk();
      return r;
    } catch (e) {
      lastErr = e;
      if (attempt < retries) await new Promise(res => setTimeout(res, 260));
    } finally {
      if (tid) clearTimeout(tid);
    }
  }
  throw lastErr;
}

// Single centralized animation application function used by BOTH external Apply buttons AND Preview Apply!
// Uses ONE single high-priority round-trip (?j=1) so applying an animation is instant (~100-250ms)!
window.applyAnimation = async function(item, triggerBtn){
  if (!item || !item.url) { toast('Select an animation first', 'err'); return false; }
  if (S.animApplying) return false;
  S.animApplying = true;
  S.animSelected = item;
  const origTxt = triggerBtn ? triggerBtn.textContent : '';
  if (triggerBtn) { triggerBtn.disabled = true; triggerBtn.textContent = 'Applying...'; }
  updateAnimSelectionUi();
  updatePreviewBanner();
  try {
    const sep = item.url.includes('?') ? '&' : '?';
    const url = item.url + sep + 'j=1';
    const res = await window.DB_ENQUEUE_REQ(async () => {
      const r = await fetchWithRetry(url, undefined, 7500, 1);
      const txt = await r.text();
      return { status: r.status, ok: r.ok, txt };
    }, true);
    if (res.status === 409) {
      toast('Device Priority Active: ' + res.txt, 'conflict');
      return false;
    }
    if (!res.ok) {
      toast('Rejected (' + res.status + '): ' + res.txt, 'err');
      return false;
    }
    let msg = res.txt;
    try {
      const j = JSON.parse(res.txt);
      if (j && j.ok) {
        msg = j.msg || item.n;
        S.status = Object.assign({}, S.status || {}, {
          mainKind: j.mainKind, emo: j.emo, scene: j.scene, ani: j.ani, activeAnim: j.activeAnim || item.n
        });
      }
    } catch {
      // Plain-text fallback (e.g., older server / mock): update local active animation fields cleanly
      S.status = Object.assign({}, S.status || {}, {
        mainKind: item.kind === 'emo' ? 0 : (item.kind === 'scene' ? 1 : 2),
        emo: item.kind === 'emo' ? item.id : (S.status ? S.status.emo : 0),
        scene: item.kind === 'scene' ? item.id : (S.status ? S.status.scene : 0),
        ani: item.kind === 'ani' ? item.id : (S.status ? S.status.ani : 0),
        activeAnim: item.n
      });
    }
    if ($('heroTitle')) $('heroTitle').textContent = S.status.activeAnim || item.n;
    if ($('chipMode')) $('chipMode').textContent = S.status.activeAnim || item.n;
    if (S.preview && S.preview.kind === item.kind && S.preview[item.kind] === item.id) {
      S.preview = null;
    }
    epTs.status = Date.now();
    updateAnimActiveCards();
    updatePreviewBanner();
    toast('Confirmed by DeskBuddy: ' + msg, 'ok');
    return true;
  } catch (e) {
    toast('DeskBuddy unreachable — check Wi-Fi connection', 'err');
    return false;
  } finally {
    S.animApplying = false;
    if (triggerBtn) { triggerBtn.disabled = false; triggerBtn.textContent = origTxt || 'Apply'; }
    updateAnimSelectionUi();
    updatePreviewBanner();
  }
};

window.applySelectedAnimation = function(){
  if (!S.animSelected) { toast('Select an animation card first', 'err'); return; }
  return window.applyAnimation(S.animSelected, $('btnAnimApplyExt'));
};

window.applyPreview = async function(){
  if (!S.preview || S.preview.locked) return;
  const p = S.preview;
  if (p.kind === 'emo' || p.kind === 'scene' || p.kind === 'ani') {
    const id = p[p.kind];
    const item = ALL_ANIMS.find(x => x.kind === p.kind && x.id === id) ||
                 { kind: p.kind, id, n: p.label, url: p.kind === 'emo' ? ('/api/emo?e=' + id) : (p.kind === 'scene' ? ('/api/scene?s=' + id) : ('/api/animal?i=' + id)) };
    await window.applyAnimation(item, $('btnApplyPreview'));
    return;
  }
  if (p.kind === 'cust' && p.url) {
    const ok = await cmd(p.url);
    if (ok) { S.preview = null; updatePreviewBanner(); }
  }
};

// ===== COMMAND SENDER (DEVICE-FIRST HTTP 409 SAFE, SERIALIZED & AUTO-RETRY!) =====
window.cmd = async function(url){
  try {
    const res = await window.DB_ENQUEUE_REQ(async () => {
      const r = await fetchWithRetry(url, undefined, 7500, 1);
      const txt = await r.text();
      return { status: r.status, ok: r.ok, txt };
    }, true);
    if (res.status === 409) {
      toast('Device Priority Active: ' + res.txt, 'conflict');
      return false;
    }
    if (!res.ok) {
      toast('Rejected (' + res.status + '): ' + res.txt, 'err');
      return false;
    }
    toast('Confirmed by DeskBuddy: ' + res.txt, 'ok');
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
  if (S.animObs) { S.animObs.disconnect(); S.animObs = null; }
  S.animCards = [];
  S.animDom = [];
  const st = S.status || {};
  const thm = (S.custom && S.custom.thm !== undefined) ? S.custom.thm : (st.thm ?? 0);
  const useIO = typeof IntersectionObserver !== 'undefined';
  if (useIO) {
    S.animObs = new IntersectionObserver(entries => {
      entries.forEach(en => {
        const rec = en.target._ac;
        if (rec) rec.vis = en.isIntersecting;
      });
    }, { rootMargin: '80px' });
  }
  list.forEach(item => {
    const isAct = (item.kind==='emo' && st.mainKind===0 && st.emo===item.id) ||
                  (item.kind==='scene' && st.mainKind===1 && st.scene===item.id) ||
                  (item.kind==='ani' && st.mainKind===2 && st.ani===item.id);
    const isSel = !!(S.animSelected && S.animSelected.kind === item.kind && S.animSelected.id === item.id);
    const card = document.createElement('div');
    card.className = 'card' + (isAct ? ' active-card' : '') + (isSel ? ' preview-card' : '');
    card.innerHTML =
      `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${item.cat}</span><span class="thumb-tag r mint${isAct?'':' hidden'}" data-live="1">LIVE</span></div>`+
      `<h4 class="c-title">${item.n}</h4>`+
      `<p class="c-desc">${item.d}</p>`+
      `<div class="c-foot">`+
        `<button class="btn-sm" data-p="1">Preview</button>`+
        `<button class="btn-pri btn-sm" data-go="1">Apply</button>`+
      `</div>`;
    const cv = card.querySelector('canvas');
    const ctx = cv.getContext('2d');
    if (item.kind === 'emo') drawDeskBuddyFace(ctx, item.id, 0, 0, thm, 0, 0.5, false);
    else if (item.kind === 'ani') drawAnimalScene(ctx, item.id, 0.5);
    else drawCuteScene(ctx, item.id, 0.5, thm);

    if (item.kind === 'scene' || item.kind === 'ani') {
      const rec = { ctx, kind: item.kind, id: item.id, vis: !useIO };
      cv._ac = rec;
      S.animCards.push(rec);
      if (S.animObs) S.animObs.observe(cv);
    }
    S.animDom.push({ card, badge: card.querySelector('[data-live]'), kind: item.kind, id: item.id });

    card.onclick = ev => {
      if (ev.target && ev.target.closest && ev.target.closest('button')) return;
      S.animSelected = item;
      updateAnimSelectionUi();
    };
    card.querySelector('[data-p]').onclick = ev => {
      ev.stopPropagation();
      setPreview({ kind: item.kind, [item.kind]: item.id, label: item.n });
    };
    const applyBtn = card.querySelector('[data-go]');
    applyBtn.onclick = ev => {
      ev.stopPropagation();
      window.applyAnimation(item, applyBtn);
    };
    grid.appendChild(card);
  });
  updateAnimSelectionUi();
}

// In-place active highlight update (zero DOM teardown -> eliminates Cute Scenes gallery flicker!)
function updateAnimActiveCards(){
  const st = S.status || {};
  for (let i = 0; i < S.animDom.length; i++) {
    const it = S.animDom[i];
    const isAct = (it.kind==='emo' && st.mainKind===0 && st.emo===it.id) ||
                  (it.kind==='scene' && st.mainKind===1 && st.scene===it.id) ||
                  (it.kind==='ani' && st.mainKind===2 && st.ani===it.id);
    it.card.classList.toggle('active-card', isAct);
    if (it.badge) it.badge.classList.toggle('hidden', !isAct);
  }
}

// ===== 4. VISUAL ARCADE CENTER =====
window.setArcadeTab = function(t){
  S.arcadeTab = t;
  document.querySelectorAll('#arcadeTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.atab === t));
  if (t === 'ghost' && window.DB_ROUTER) window.DB_ROUTER.fetchEndpoint('gh', '/api/ghost', d => { S.ghost = d; renderArcade(); });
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
  ensureAnimLoop();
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

// ===== 5. IDENTITY & CUSTOMIZATION STUDIO =====
window.setStudioTab = function(t){
  S.studioTab = t;
  document.querySelectorAll('#studioTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.stab === t));
  renderStudio();
};
window.setExprCat = function(c){ S.exprCat = c; renderStudio(); };

function renderStudio(){
  const box = $('studioContent');
  const c = S.custom || {thm:0,acc:0,eye:0,thmMask:7,accMask:15,eyeMask:7,ani:true,sec:true,cat:0,frq:1,pre:6,preName:'Custom',preMask:3,expr:1,exprName:'Curious Gaze',exprMask:63,grt:0,grtName:'Warm',grtMask:7,int:1,intName:'Balanced',fx:0,fxName:'None',fxMask:7,fav:0,favName:'Auto Mix'};
  const st = S.status || {};
  if ($('studioIdentityBadge')) $('studioIdentityBadge').textContent = 'Identity: ' + (c.preName || 'Custom');
  if ($('identitySummaryBar')) {
    $('identitySummaryBar').innerHTML = [
      ['Identity', c.preName || 'Custom'],
      ['Expression', c.exprName || 'Curious Gaze'],
      ['Greeting', c.grtName || 'Warm'],
      ['Reaction', c.intName || 'Balanced'],
      ['Ambient FX', c.fxName || 'None'],
      ['Fav Idle', c.favName || 'Auto Mix']
    ].map(x => `<div class="id-chip"><span>${x[0]}</span><b>${x[1]}</b></div>`).join('');
  }
  box.innerHTML = '';

  if (S.studioTab === 'pre') {
    const grid = document.createElement('div');
    grid.className = 'grid-studio';
    const mask = c.preMask ?? 3;
    ID_PRESETS.forEach(pr => {
      const unl = (mask & (1 << pr.id)) !== 0;
      const isAct = (c.pre ?? 6) === pr.id;
      const isPrev = S.preview && S.preview.kind === 'cust' && S.preview.pre === pr.id;
      const card = document.createElement('div');
      card.className = 'card' + (isPrev ? ' preview-card' : (isAct ? ' active-card' : '')) + (!unl ? ' locked-card' : '');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag ${unl?'mint':'coral'}">${isAct?'ACTIVE':(unl?'READY':'LOCKED')}</span></div>`+
        `<h4 class="c-title">${pr.n}</h4><p class="c-desc">${unl ? pr.d : ('Unlock: ' + pr.req)}</p>`+
        `<div class="c-foot">`+
          `<button class="btn-sm" data-p="1">Preview</button>`+
          `<button class="btn-pri btn-sm" data-go="1" ${!unl?'disabled':''}>${isAct?'Applied':'Apply Preset'}</button>`+
        `</div>`;
      drawDeskBuddyFace(card.querySelector('canvas').getContext('2d'), pr.emo, pr.eye, pr.acc, pr.thm, st.evoStg ?? 0, 0.5, false, pr.fx, pr.aura);
      card.querySelector('[data-p]').onclick = () => setPreview({
        kind:'cust', pre:pr.id, thm:pr.thm, acc:pr.acc, eye:pr.eye, emo:pr.emo, fx:pr.fx, aura:pr.aura,
        locked:!unl, req:pr.req, label: pr.n + ' Identity', url: '/api/custom/set?pre=' + pr.id
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/custom/set?pre=' + pr.id);
      grid.appendChild(card);
    });
    box.appendChild(grid);
  } else if (S.studioTab === 'expr') {
    const cats = ['All','Core','Rare','Bond','Evolution'];
    const bar = document.createElement('div');
    bar.className = 'tabs'; bar.style.marginBottom = '8px';
    bar.innerHTML = cats.map(k => `<button class="tab${S.exprCat===k?' act':''}" onclick="setExprCat('${k}')">${k}</button>`).join('');
    box.appendChild(bar);
    const grid = document.createElement('div');
    grid.className = 'grid-studio';
    const mask = c.exprMask ?? 63;
    ID_EXPRS.filter(e => S.exprCat === 'All' || e.cat === S.exprCat).forEach(ex => {
      const unl = (mask & (1 << ex.id)) !== 0;
      const isAct = (c.expr ?? 1) === ex.id;
      const isPrev = S.preview && S.preview.kind === 'cust' && S.preview.expr === ex.id;
      const card = document.createElement('div');
      card.className = 'card' + (isPrev ? ' preview-card' : (isAct ? ' active-card' : '')) + (!unl ? ' locked-card' : '');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${ex.cat}</span><span class="thumb-tag r ${unl?'mint':'coral'}">${isAct?'ACTIVE':(unl?'OPEN':'LOCKED')}</span></div>`+
        `<h4 class="c-title">${ex.n}</h4><p class="c-desc">${unl ? ex.d : ('Unlock: ' + ex.req)}</p>`+
        `<div class="c-foot">`+
          `<button class="btn-sm" data-p="1">Preview</button>`+
          `<button class="btn-pri btn-sm" data-go="1" ${!unl?'disabled':''}>${isAct?'Selected':'Set Expr'}</button>`+
        `</div>`;
      drawDeskBuddyFace(card.querySelector('canvas').getContext('2d'), ex.emo, c.eye ?? 0, c.acc ?? 0, c.thm ?? 0, st.evoStg ?? 0, 0.5, false, c.fx ?? 0, ex.aura);
      card.querySelector('[data-p]').onclick = () => setPreview({
        kind:'cust', expr:ex.id, thm:c.thm ?? 0, acc:c.acc ?? 0, eye:c.eye ?? 0, emo:ex.emo, fx:c.fx ?? 0, aura:ex.aura,
        locked:!unl, req:ex.req, label: ex.n, url: '/api/custom/set?expr=' + ex.id
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/custom/set?expr=' + ex.id);
      grid.appendChild(card);
    });
    box.appendChild(grid);
  } else if (S.studioTab === 'thm' || S.studioTab === 'acc' || S.studioTab === 'eye') {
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
      drawDeskBuddyFace(ctx, st.emo ?? 0, pEye, pAcc, pThm, st.evoStg ?? 0, 0.5, false, c.fx ?? 0, 0);

      card.querySelector('[data-p]').onclick = () => setPreview({
        kind:'cust', thm:pThm, acc:pAcc, eye:pEye, fx:c.fx ?? 0, locked:!unl, req:item.req,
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
    // Visual Ambient Effects + Greeting Style + Reaction Intensity + Favorite Idle + Idle/Secrets
    const fxWrap = document.createElement('div');
    fxWrap.innerHTML = `<div class="meta-k" style="margin-bottom:6px">Ambient Visual Effects (Live OLED &amp; Preview Overlay)</div><div id="idFxGrid" class="id-fx-grid"></div>`;
    box.appendChild(fxWrap);
    const fxGrid = fxWrap.querySelector('#idFxGrid');
    const fxMask = c.fxMask ?? 7;
    ID_FX.forEach(fx => {
      const unl = (fxMask & (1 << fx.id)) !== 0;
      const isAct = (c.fx ?? 0) === fx.id;
      const card = document.createElement('div');
      card.className = 'card' + (isAct ? ' active-card' : '') + (!unl ? ' locked-card' : '');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag ${unl?'mint':'coral'}">${isAct?'ACTIVE':(unl?fx.req:'LOCKED')}</span></div>`+
        `<h4 class="c-title">${fx.n}</h4><p class="c-desc">${fx.d}</p>`+
        `<div class="c-foot"><button class="btn-sm" data-p="1">Preview</button><button class="btn-pri btn-sm" data-go="1" ${!unl?'disabled':''}>${isAct?'Active':'Use FX'}</button></div>`;
      drawDeskBuddyFace(card.querySelector('canvas').getContext('2d'), st.emo ?? 0, c.eye ?? 0, c.acc ?? 0, c.thm ?? 0, st.evoStg ?? 0, 0.5, false, fx.id, 0);
      card.querySelector('[data-p]').onclick = () => setPreview({
        kind:'cust', thm:c.thm ?? 0, acc:c.acc ?? 0, eye:c.eye ?? 0, fx:fx.id, locked:!unl, req:fx.req,
        label: fx.n + ' FX', url: '/api/custom/set?fx=' + fx.id
      });
      card.querySelector('[data-go]').onclick = () => cmd('/api/custom/set?fx=' + fx.id);
      fxGrid.appendChild(card);
    });

    const grtMask = c.grtMask ?? 7;
    const prefsDiv = document.createElement('div');
    prefsDiv.innerHTML = `
      <div class="cols2" style="margin-bottom:10px">
        <div class="panel">
          <h3>Greeting Style &amp; Reaction Intensity</h3>
          <div class="meta-k" style="margin-bottom:6px">Home Greeting (Current: ${c.grtName||'Warm'})</div>
          <div class="actions-row" style="margin-bottom:10px">
            ${ID_GREETS.map(g => {
              const u = (grtMask & (1 << g.id)) !== 0;
              return `<button class="${(c.grt??0)===g.id?'btn-pri':''} btn-sm" ${!u?'disabled':''} title="${g.cap} (${g.req})" onclick="cmd('/api/custom/set?grt=${g.id}')">${g.n}${!u?' [L]':''}</button>`;
            }).join('')}
          </div>
          <div class="meta-k" style="margin-bottom:6px">Reaction Intensity (Current: ${c.intName||'Balanced'})</div>
          <div class="actions-row">
            ${['Subtle','Balanced','Expressive'].map((n,i)=>`<button class="${(c.int??1)===i?'btn-mint':''} btn-sm" onclick="cmd('/api/custom/set?int=${i}')">${n}</button>`).join('')}
          </div>
        </div>
        <div class="panel">
          <h3>Favorite Idle Animation</h3>
          <div class="meta-k" style="margin-bottom:6px">Biases Home idle showcase cleanly (Current: ${c.favName||'Auto Mix'})</div>
          <div class="actions-row">
            ${ID_FAVS.map((n,i)=>`<button class="${(c.fav??0)===i?'btn-pri':''} btn-sm" onclick="cmd('/api/custom/set?fav=${i}')">${n}</button>`).join('')}
          </div>
        </div>
      </div>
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
            <button onclick="cmd('/api/mode?m=cust')">Open OLED Identity</button>
          </div>
        </div>
      </div>`;
    box.appendChild(prefsDiv);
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
  } else if (id === 14) { // Ascension Core
    strokeCircle(ctx, 64, 32, 20, '#b8a0ff'); strokeCircle(ctx, 64, 32, 12, '#35f3ff'); fillCircle(ctx, 64, 32, 5, '#ffbe55');
  } else if (id === 15) { // Path Crest
    ctx.strokeStyle = '#4df2b2'; ctx.beginPath(); ctx.moveTo(44,32); ctx.lineTo(84,32); ctx.moveTo(64,12); ctx.lineTo(64,52); ctx.stroke();
    strokeCircle(ctx, 64, 32, 13, '#35f3ff'); fillCircle(ctx, 64, 32, 4, '#4df2b2');
  } else if (id === 16) { // Resonance Gem
    ctx.strokeStyle = '#ff7c98'; ctx.beginPath(); ctx.moveTo(64,8); ctx.lineTo(84,32); ctx.lineTo(64,56); ctx.lineTo(44,32); ctx.closePath(); ctx.stroke();
    fillCircle(ctx, 64, 32, 7, '#b8a0ff');
  } else if (id === 17) { // Eternal Relic
    drawAccessoryOverlay(ctx, 5, 0.5, '#ffbe55'); strokeCircle(ctx, 64, 36, 16, '#b8a0ff'); fillCircle(ctx, 64, 36, 5, '#ffbe55');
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
  const lg = S.legacy || {bondLvl:0,bondName:'New Companion',bondPerk:'Warm hello greetings',bondPts:0,bondNext:40,bondPct:0,resRank:0,resName:'Pre-Resonance',resTag:'R0',resPerk:'Reach Legendary Bond + 3 Sources',resSrc:0,resTot:16,resMask:0,resDt:[],synCnt:0,synTot:4,synMask:0,exhDone:0,exhTot:18,exhMask:0,exhDt:[],storyDone:1,storyTot:5,storyMask:1,storyDt:[]};
  const ev = S.evo || {};
  if ($('legBondBadge'))  $('legBondBadge').textContent = (lg.resRank > 0) ? (lg.bondName + ' · ' + lg.resName) : (lg.bondName || 'New Companion');
  if ($('legExhBadge'))   $('legExhBadge').textContent  = (lg.exhDone||0) + '/' + (lg.exhTot||18) + ' Museum';
  if ($('legStoryBadge')) $('legStoryBadge').textContent= (lg.storyDone||1) + '/' + (lg.storyTot||5) + ' Story';

  if (S.legTab === 'bond') {
    const isMax = (lg.bondLvl || 0) >= 4;
    const resPct = Math.min(100, Math.round(((lg.resSrc || 0) * 100) / Math.max(1, lg.resTot || 16)));
    const rMask = lg.resMask || 0;
    const rDt   = lg.resDt || [];
    const sMask = lg.synMask || 0;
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
      }).join('') + `</div>`+
      `<div class="res-block">`+
        `<div class="msn-top"><span>&#10024; Bond Resonance (Beyond Legendary): <b>${lg.resName||'Pre-Resonance'}</b></span><span class="badge vio">${lg.resSrc||0}/${lg.resTot||16} Unique Sources</span></div>`+
        `<div class="bar-track"><div class="bar-fill achm-fill-t4" style="width:${resPct}%"></div></div>`+
        `<div class="asc-ranks">` + RES_RANKS.map(rk => {
          const done = (lg.resRank || 0) >= rk.r;
          const cur  = (lg.resRank || 0) === rk.r;
          const dt   = rDt[rk.r - 1] || 0;
          return `<div class="asc-rank${done?' on':''}${cur?' cur':''}">`+
            `<div class="msn-top"><span>${rk.t}</span><span class="badge ${done?'mint':''}">${rk.src}/16</span></div>`+
            `<div style="font-size:11.5px;font-weight:800">${rk.n}</div>`+
            `<div class="sec-sub" style="margin:0">${rk.p}</div>`+
            `<div class="achm-meta"><span>+${rk.xp} XP</span>${dt?'<span class="mono">'+dt+'</span>':''}</div>`+
          `</div>`;
        }).join('') + `</div>`+
        `<div class="meta-k">Unique Non-Farmable Resonance Sources (${lg.resSrc||0}/16)</div>`+
        `<div class="res-srcs">` + RES_SOURCES.map((lbl, idx) =>
          `<span class="res-pill${(rMask & (1 << idx)) ? ' on' : ''}">${(rMask & (1 << idx)) ? '&#10003; ' : ''}${lbl}</span>`
        ).join('') + `</div>`+
        `<div class="meta-k">Evolution &times; Bond Synergy Combinations (${lg.synCnt||0}/${lg.synTot||4})</div>`+
        `<div class="res-syn-grid">` + SYNERGIES.map(sy => {
          const done = (sMask & (1 << sy.id)) !== 0;
          return `<div class="res-syn${done?' on':''}">`+
            `<div class="msn-top"><span>${done?'&#11088; ':'&#128274; '}${sy.n}</span><span class="badge ${done?'amber':''}">+${sy.xp} XP</span></div>`+
            `<div class="sec-sub" style="margin:0">${sy.c}</div>`+
            `<div class="sec-sub" style="margin:0;color:var(--txt)">${sy.r}</div>`+
          `</div>`;
        }).join('') + `</div>`+
      `</div>`;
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
      const extra = (e.id === 15 && unl && ev.pathName) ? (' · Variant: ' + ev.pathName) : '';
      const card = document.createElement('div');
      card.className = 'card' + (unl ? ' active-card' : ' locked-card');
      card.innerHTML =
        `<div class="thumb"><canvas width="128" height="64"></canvas><span class="thumb-tag">${e.cat}</span><span class="thumb-tag r ${unl?'mint':'coral'}">${unl?'OWNED':'LOCKED'}</span></div>`+
        `<h4 class="c-title">${e.n}<span class="leg-rar r${e.rar}">${LEG_RARS[e.rar]}</span></h4>`+
        `<p class="c-desc">${unl ? (e.d + extra) : ('Unlock: ' + e.cond)}</p>`+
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

function renderAscension(){
  const ev = S.evo || {stg:0,stgName:'Baby Bot',lvl:1,totXp:0,asc:0,ascName:'Pre-Ascension',ascGreet:'Ready to grow!',path:0,pathName:'Unbound',pathUnl:false,pSeen:0,pSw:0,mCnt:0,mTot:10,mMask:0,aDt:[0,0,0,0,0]};
  if ($('ascRankBadge')) $('ascRankBadge').textContent = (ev.asc > 0 ? ev.ascTag + ' · ' : '') + (ev.ascName || 'Pre-Ascension');
  if ($('ascPathBadge')) $('ascPathBadge').textContent = 'Path: ' + (ev.pathName || 'Unbound');
  if ($('ascSub')) $('ascSub').textContent = (ev.ascGreet || 'Milestone advancement beyond Elite Bot') + ' · Path Switches: ' + (ev.pSw || 0) + ' (zero XP reset).';
  if ($('ascMCount')) $('ascMCount').textContent = (ev.mCnt || 0) + '/' + (ev.mTot || 10);

  if ($('ascRanks')) {
    const aDt = ev.aDt || [];
    $('ascRanks').innerHTML = ASC_RANKS.map(rk => {
      const done = (ev.asc || 0) >= rk.r;
      const cur  = (ev.asc || 0) === rk.r;
      const dt   = aDt[rk.r - 1] || 0;
      return `<div class="asc-rank${done?' on':''}${cur?' cur':''}">`+
        `<div class="msn-top"><span>${rk.t}</span><span class="badge ${done?'mint':''}">Lv${rk.lvl} · ${rk.m}M</span></div>`+
        `<div style="font-size:11.5px;font-weight:800">${rk.n}</div>`+
        `<div class="sec-sub" style="margin:0">${rk.rew}</div>`+
        `<div class="achm-meta"><span>+${rk.xp} XP</span>${dt?'<span class="mono">'+dt+'</span>':''}</div>`+
      `</div>`;
    }).join('');
  }
  if ($('ascPaths')) {
    $('ascPaths').innerHTML = EVO_PATHS.map(pt => {
      const act = (ev.path || 0) === pt.id;
      return `<div class="asc-path${act?' act':''}">`+
        `<div class="msn-top"><span>${pt.n}</span><span class="badge ${act?'mint':''}">${act?'ACTIVE':pt.f}</span></div>`+
        `<div class="sec-sub" style="margin:0">${pt.p}</div>`+
        `<button class="${act?'btn-mint':'btn-pri'} btn-sm" ${!ev.pathUnl?'disabled':''} onclick="cmd('/api/evo/path?p=${pt.id}')">${act?'Active Path':(ev.pathUnl?'Attune Path':'Unlock at Elite')}</button>`+
      `</div>`;
    }).join('');
  }
  if ($('ascMilestones')) {
    const mMask = ev.mMask || 0;
    $('ascMilestones').innerHTML = ASC_MILESTONES.map((lbl, idx) => {
      const done = (mMask & (1 << idx)) !== 0;
      return `<div class="asc-m${done?' on':''}">${done?'&#10003; ':'&#9711; '}${lbl}</div>`;
    }).join('');
  }
}

window.setWorldEvtFilter = function(f){
  S.wevtFilter = String(f);
  document.querySelectorAll('#wevtFilterTabs .tab').forEach(b => b.classList.toggle('act', b.dataset.wfil === S.wevtFilter));
  renderWorldEvents();
};

window.visitActiveWorldEvent = function(){
  const we = S.wevt;
  if (!we || we.act === undefined || we.act < 0 || we.actArea < 0) return;
  cmd('/api/world/visit?a=' + we.actArea);
};

function renderWorldEvents(){
  const we = S.wevt || {act:-1,actName:'None',actArea:-1,actAreaName:'',actCat:'',actRar:0,actRarName:'',actRem:0,actDone:false,disc:0,tot:15,discMask:0,eligMask:1,exp:0,hist:[]};
  const hasAct = (we.act !== undefined && we.act >= 0 && we.act < WORLD_EVENTS_META.length);
  if ($('wevtCountBadge')) $('wevtCountBadge').textContent = (we.disc || 0) + '/' + (we.tot || 15) + ' Discovered';
  if ($('wevtActBadge')) {
    $('wevtActBadge').textContent = hasAct ? ('LIVE · ' + (we.actAreaName || 'World')) : 'Quiet Realm';
    $('wevtActBadge').className = 'badge ' + (hasAct ? 'cy' : 'mint');
  }
  if ($('btnWevtVisit')) $('btnWevtVisit').disabled = !hasAct;

  if ($('wevtActiveBanner')) {
    if (hasAct) {
      const rarIdx = Math.max(0, Math.min(4, we.actRar || 0));
      $('wevtActiveBanner').innerHTML =
        `<div>`+
          `<div style="font-size:13px;font-weight:800">&#10024; ${we.actName} <span class="leg-rar r${rarIdx}">${we.actRarName||WEVT_RARS[rarIdx]}</span> <span class="badge">${we.actCat||'World'}</span></div>`+
          `<div class="sec-sub" style="margin:2px 0 0">Area: <b>${we.actAreaName}</b> &middot; ${we.actDone ? 'Interacted &amp; Discovered!' : 'Visit area &amp; tap GPIO4 to interact!'} &middot; Experienced: ${we.exp||0}</div>`+
        `</div>`+
        `<div class="actions-row"><span class="badge amber mono">${we.actRem||0}s left</span></div>`;
    } else {
      $('wevtActiveBanner').innerHTML =
        `<div><div style="font-size:12.5px;font-weight:700">No active temporary event right now</div>`+
        `<div class="sec-sub" style="margin:2px 0 0">Areas are in their calm natural state &middot; Events roll automatically or via "Roll World Event". Experienced: ${we.exp||0}</div></div>`+
        `<span class="badge mint">STANDBY</span>`;
    }
  }

  if ($('wevtGrid')) {
    const dMask = we.discMask || 0;
    const eMask = we.eligMask || 0;
    const list = S.wevtFilter === 'all' ? WORLD_EVENTS_META : WORLD_EVENTS_META.filter(e => String(e.a) === S.wevtFilter);
    $('wevtGrid').innerHTML = list.map(ev => {
      const isLive = hasAct && we.act === ev.id;
      const isDisc = (dMask & (1 << ev.id)) !== 0;
      const isElig = (eMask & (1 << ev.id)) !== 0;
      const areaNm = (WORLDS[ev.a] && WORLDS[ev.a].n) || 'World';
      const cls = isLive ? ' live' : (isDisc ? ' disc' : (!isElig ? ' lock' : ''));
      const stTxt = isLive ? 'LIVE NOW' : (isDisc ? 'DISCOVERED' : (isElig ? 'ELIGIBLE' : 'LOCKED'));
      const stCls = isLive ? 'cy' : (isDisc ? 'mint' : (isElig ? 'amber' : 'coral'));
      return `<div class="wevt-card${cls}">`+
        `<div class="msn-top"><span style="font-size:11.5px;font-weight:800">${ev.n}</span><span class="leg-rar r${ev.rar}">${WEVT_RARS[ev.rar]}</span></div>`+
        `<div class="achm-meta"><span>${areaNm} &middot; ${ev.cat}</span><span class="badge ${stCls}">${stTxt}</span></div>`+
        `<div class="sec-sub" style="margin:0">${ev.cond}</div>`+
        `<div class="achm-meta"><span>+${ev.xp} XP (1x)</span><span class="mono">${ev.dur}s</span></div>`+
      `</div>`;
    }).join('');
  }

  if ($('wevtHist')) {
    const h = we.hist || [];
    $('wevtHist').innerHTML = h.length
      ? h.map(x => `<div class="life-item"><div class="msn-top"><span>${x.n} <span class="leg-rar r${x.r||0}">${WEVT_RARS[x.r||0]}</span></span><span class="mono" style="font-size:10px">${x.ago}s ago</span></div><div class="sec-sub" style="margin:0">${x.a} &middot; ${x.ok ? 'Interacted &#10003;' : 'Observed / Expired'}</div></div>`).join('')
      : '<div class="muted" style="font-size:11px">No temporary world events logged this session yet.</div>';
  }
}

window.toggleLifeQuiet = function(){
  const cur = !!(S.life && S.life.quiet);
  cmd('/api/life/cfg?q=' + (cur ? 0 : 1));
};

function renderLife(){
  const lf = S.life || {mode:2,modeName:'Lively',quiet:false,state:'CALM_IDLE',active:false,evt:'None',detail:'',nextSec:0,total:0,seenMask:0,lowBatt:false,hist:[]};
  const st = lf.state || 'CALM_IDLE';
  if ($('lifeStateBadge')) {
    $('lifeStateBadge').textContent = st;
    $('lifeStateBadge').className = 'badge ' + (st==='ACTIVE'?'cy':(st==='PAUSED'||st==='LOW_BATTERY'?'amber':(st==='USER_PRIORITY'?'vio':'mint')));
  }
  if ($('lifeModeBadge')) $('lifeModeBadge').textContent = lf.modeName || 'Lively';
  if ($('btnLifeLively')) $('btnLifeLively').className = (lf.mode===2?'btn-mint ':'') + 'btn-sm';
  if ($('btnLifeCalm'))   $('btnLifeCalm').className   = (lf.mode===1?'btn-mint ':'') + 'btn-sm';
  if ($('btnLifeOff'))    $('btnLifeOff').className    = (lf.mode===0?'btn-amber ':'') + 'btn-sm';
  if ($('btnLifeQuiet'))  $('btnLifeQuiet').textContent = lf.quiet ? 'Audio: Quiet' : 'Audio: Soft';

  if ($('lifeStats')) {
    let seen = 0, m = lf.seenMask || 0;
    while (m) { m &= (m - 1); seen++; }
    $('lifeStats').innerHTML = [
      ['Current Act', lf.active ? (lf.evt || 'Active') : 'Calm Idle'],
      ['Next Cycle', lf.mode === 0 ? 'Paused' : (lf.active ? 'Running' : ((lf.nextSec || 0) + 's'))],
      ['Acts Today', lf.total || 0],
      ['Variety Seen', seen + '/10']
    ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:13px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
  }
  if ($('lifeSub')) {
    $('lifeSub').textContent = lf.active && lf.detail
      ? ('Now: ' + lf.evt + ' · "' + lf.detail + '" (yields instantly to GPIO4/GPIO5)')
      : ('Context-aware companion behavior · Battery guard: ' + (lf.lowBatt ? 'LOW-POWER THROTTLED' : 'Normal') + '.');
  }
  if ($('lifeHist')) {
    const h = lf.hist || [];
    $('lifeHist').innerHTML = h.length
      ? h.map(x => `<div class="life-item"><div class="msn-top"><span>${x.n}</span><span class="mono" style="font-size:10px">${x.ago}s ago</span></div><div class="sec-sub" style="margin:0">${x.d}</div></div>`).join('')
      : '<div class="muted" style="font-size:11px">No autonomous events recorded yet — DeskBuddy acts naturally while idle on Home.</div>';
  }
}

function renderLyrics(){
  const st = S.status || {};
  const cur = st.presetIdx ?? 0;
  $('lrcNowBadge').textContent = (st.title || LRCS[cur] || 'DJ') + ' · ' + (st.tempoBpm || 118) + ' BPM';
  $('lrcGrid').innerHTML = LRCS.map((n, i) =>
    `<button class="${i===cur?'btn-pri':''} btn-sm" onclick="cmd('/api/sample?i=${i}')">${i+1}. ${n}</button>`
  ).join('');
}

// ===== PHASE 13 SMART DESK & PHASE 12 DIAGNOSTICS =====
function renderSmartDesk(){
  const d = S.desk || {id:0,name:'Work',cap:'Deep work mode',quick:'Pomodoro',dim:false,auto:false,life:'Calm',quiet:true,ble:false,sent:0,wifi:false,rssi:0,last:'None',ok:false};
  if ($('deskProfBadge')) $('deskProfBadge').textContent = d.name || 'Work';
  if ($('deskBleBadge')) {
    $('deskBleBadge').textContent = d.ble ? ('BLE Live (' + (d.sent || 0) + ' sent)') : 'BLE Advertising';
    $('deskBleBadge').className = 'badge ' + (d.ble ? 'mint' : 'amber');
  }
  document.querySelectorAll('#deskProfBtns [data-dprof]').forEach(b => {
    const act = Number(b.dataset.dprof) === (d.id ?? 0);
    b.className = (act ? 'btn-pri ' : '') + 'btn-sm';
  });
  if ($('deskPrefs')) {
    $('deskPrefs').innerHTML = [
      ['AutoMood', d.auto ? 'ON' : 'OFF'],
      ['OLED Dim', d.dim ? 'ON' : 'OFF'],
      ['Auto Life', d.life || 'Calm'],
      ['Quick Tool', d.quick || 'Pomodoro']
    ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:12.5px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
  }
  if ($('deskLastMedia')) {
    $('deskLastMedia').textContent = 'Caption: "' + (d.cap || '') + '" · Last BLE Action: ' + (d.last || 'None');
  }
}

function renderDiagnostics(){
  const dg = S.diag || {overall:'Unknown',memH:'Unknown',connH:'Unknown',battH:'Unknown',heap:0,minHeap:0,maxBlk:0,appK:0,freeAppK:0,up:0,boot:0,rst:'Unknown',abn:0,oledOk:false,oledAddr:0,i2cAck:false,nvsOk:false,wifi:'DISCONNECTED',rssi:0,ble:false,battValid:false,battMock:false,battRaw:0,battFilt:0,battState:'NORMAL',tOled:'UNTESTED',tTouch:'UNTESTED',tBtn:'UNTESTED',tBuz:'UNTESTED',tBatt:'UNTESTED',tNvs:'UNTESTED',tHits:0,bHits:0,errTot:0,errs:[]};
  const ov = dg.overall || 'Unknown';
  if ($('diagOverallBadge')) {
    $('diagOverallBadge').textContent = ov;
    $('diagOverallBadge').className = 'badge ' + (ov==='Healthy'?'mint':(ov==='Attention'?'amber':(ov==='Warning'||ov==='Critical'?'coral':'')));
  }
  if ($('diagStats')) {
    const battLbl = dg.battValid ? (dg.battFilt.toFixed(2) + 'V LIVE') : ('USB/UNCAL (' + (dg.battRaw||0).toFixed(2) + 'V)');
    $('diagStats').innerHTML = [
      ['Free Heap', dg.heap ? (dg.heap + ' B') : 'Unavailable'],
      ['Min Free', dg.minHeap ? (dg.minHeap + ' B') : 'Unavailable'],
      ['Max Block', dg.maxBlk ? (dg.maxBlk + ' B') : 'Unavailable'],
      ['Flash App', dg.appK ? (dg.appK + 'K / ' + (dg.freeAppK||0) + 'K') : 'Unavailable'],
      ['Uptime', (dg.up || 0) + 's · Boot #' + (dg.boot || 0)],
      ['Reset Reason', (dg.rst || 'Unknown') + (dg.abn ? (' (' + dg.abn + ' abn)') : '')],
      ['OLED I2C', dg.oledOk ? ('0x' + (dg.oledAddr||60).toString(16).toUpperCase() + (dg.i2cAck ? ' ACK' : ' NACK')) : 'FAIL'],
      ['NVS Storage', dg.nvsOk ? 'OK' : 'FAIL'],
      ['Wi-Fi / BLE', (dg.wifi||'OFF') + ' · BLE:' + (dg.ble?'ON':'ADV')],
      ['Battery ADC0', battLbl]
    ].map(x => `<div class="stat-tile"><div class="stat-n" style="font-size:11.5px">${x[1]}</div><div class="stat-l">${x[0]}</div></div>`).join('');
  }
  if ($('diagTests')) {
    const cls = s => s==='PASS' ? ' pass' : (s==='ATTN' ? ' attn' : (s==='FAIL' ? ' fail' : ''));
    const tests = [
      ['OLED I2C', dg.tOled || 'UNTESTED'],
      ['Touch G4', (dg.tTouch || 'UNTESTED') + ' (' + (dg.tHits||0) + ')'],
      ['Button G5', (dg.tBtn || 'UNTESTED') + ' (' + (dg.bHits||0) + ')'],
      ['Buzzer G3', dg.tBuz || 'UNTESTED'],
      ['Batt ADC0', dg.tBatt || 'UNTESTED'],
      ['NVS Probe', dg.tNvs || 'UNTESTED']
    ];
    $('diagTests').innerHTML = tests.map(t => `<div class="diag-pill${cls(t[1].split(' ')[0])}"><span class="muted">${t[0]}</span><b>${t[1]}</b></div>`).join('');
  }
  if ($('diagErrs')) {
    const errs = dg.errs || [];
    $('diagErrs').innerHTML = errs.length
      ? errs.map(e => `<div class="life-item"><div class="msn-top"><span>${e.n}</span><span class="badge ${e.s==='Healthy'?'mint':(e.s==='Attention'?'amber':'coral')}">x${e.c} · ${e.u}s</span></div></div>`).join('')
      : '<div class="muted" style="font-size:11px">No diagnostic errors recorded this session.</div>';
  }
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
  if ($('navConnDot')) $('navConnDot').className = 'brand-dot';
  if ($('navEvoMini')) $('navEvoMini').textContent = (j.evoStage||'Baby Bot') + ' · L' + (j.evoLvl||1);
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

  // Page 1: Device Information Dashboard cards (real ESP32-C3 telemetry!)
  if ($('devNetVal')) {
    $('devNetVal').textContent = j.wifiSsid ? (j.wifiSsid + ' (' + rssi + ' dBm)') : (j.wifiState || 'Offline');
    $('devNetSub').textContent = (j.wifiIp ? ('IP ' + j.wifiIp + ' · ') : '') + 'http://miniagent.local/';
  }
  if ($('devBleVal')) {
    $('devBleVal').textContent = j.bleConnected ? 'BLE HID Connected' : 'BLE Advertising';
    $('devBleSub').textContent = 'Consumer Control HID · GPIO4/GPIO5 priority active';
  }
  if ($('devCompVal')) {
    $('devCompVal').textContent = (j.evoStage||'Baby Bot') + ' · Level ' + (j.evoLvl||1) + ' (' + (j.evoPct||0) + '%)';
    $('devCompSub').textContent = 'Active: ' + (j.activeAnim||'Pet') + ' · Personality: ' + (j.persName||'Playful') + ' · Ach: ' + (j.ach||0) + '/' + (j.achTot||14);
  }
  if ($('devMemVal')) {
    $('devMemVal').textContent = ((j.freeHeap||0) / 1024).toFixed(1) + ' KB Free';
    $('devMemSub').textContent = 'Max Block: ' + ((j.maxBlk||0) / 1024).toFixed(1) + ' KB · Power: ' + (j.batterySource||'USB') + (j.batterySource==='LIVE' ? (' ' + (j.batteryVolts||0).toFixed(2) + 'V') : '');
  }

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
  const lrcSig = (j.presetIdx ?? '') + '|' + (j.tempoBpm ?? '') + '|' + (j.title || '');
  if (S._lrcSig !== lrcSig) { S._lrcSig = lrcSig; renderLyrics(); }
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

// ===== MULTI-PAGE ROUTER + PAGE-SCOPED POLLING (ZERO INACTIVE PAGE OVERHEAD!) =====
window.__DB_NET_LOG__ = window.__DB_NET_LOG__ || [];
const epTs = {}, epInflight = {};
let pollBusy = false, animGalleryBuilt = false;

async function fetchJson(u){
  window.__DB_NET_LOG__.push({ url: u, t: Date.now() });
  if (window.__DB_NET_LOG__.length > 200) window.__DB_NET_LOG__.shift();
  return window.DB_ENQUEUE_REQ(async () => {
    const r = await fetchWithRetry(u, undefined, 7500, 1);
    if (!r.ok) throw new Error(r.status);
    return await r.json();
  }, false);
}

function changedSig(key, obj){
  const s = JSON.stringify(obj);
  if (S.sig[key] === s) return false;
  S.sig[key] = s;
  return true;
}

const PAGE_META = {
  device:     { id: 'sec-device',     label: 'Device Info',        title: 'DeskBuddy — Device Information' },
  character:  { id: 'sec-character',  label: 'Character',          title: 'DeskBuddy — Character Showcase' },
  animations: { id: 'sec-animations', label: 'Animations',         title: 'DeskBuddy — Animation Gallery' },
  arcade:     { id: 'sec-arcade',     label: 'Arcade',             title: 'DeskBuddy — Arcade Gallery' },
  studio:     { id: 'sec-studio',     label: 'Studio',             title: 'DeskBuddy — Customization Studio' },
  features:   { id: 'sec-features',   label: 'More Features',      title: 'DeskBuddy — Remaining Features' }
};

const RF_META = {
  'world':         { sec: 'sec-world',    pane: 'rfWorldCore',           label: 'Living World & AI',        desc: '100% local on-device AI memory, behavioral traits, and 5 discoverable world areas.' },
  'world-events':  { sec: 'sec-world',    pane: 'worldEventsPanel',      label: 'World Events',             desc: 'Dynamic temporary occurrences across all 5 realms with exact-once discoveries.' },
  'dimensions':    { sec: 'sec-world',    pane: 'p23DimensionsPanel',    label: 'Secret Dimensions',        desc: 'Four hidden post-progression realms with spoiler-free clues and discovery points.' },
  'life':          { sec: 'sec-world',    pane: 'lifePanel',             label: 'Autonomous Life',          desc: 'Context-aware independent companion idle behavior with physical input priority.' },
  'legacy':        { sec: 'sec-world',    pane: 'legacyPanel',           label: 'Living Legacy',            desc: 'Bond & Resonance progression, 18-exhibit Living Museum, and 5 Story Chapters.' },
  'progress':      { sec: 'sec-progress', pane: 'rfProgressCore',        label: 'Achievements & Ascension', desc: 'Daily missions, Evolution Ascension & Paths, and 56-tier Achievement Mastery.' },
  'constellation': { sec: 'sec-progress', pane: 'p23ConstellationPanel', label: 'Constellation Map',        desc: 'Connected 12-star milestone DAG with reversible Action/Spirit build choices.' },
  'timeline':      { sec: 'sec-progress', pane: 'p23TimelinePanel',      label: 'Memory Timeline',          desc: 'Chronological life milestones captured from authentic gameplay and discoveries.' },
  'postcards':     { sec: 'sec-progress', pane: 'p23TimelinePanel',      label: 'Digital Postcards',        desc: '12 collectible souvenir postcards unlocked through real companion milestones.' },
  'highlights':    { sec: 'sec-progress', pane: 'p23HighlightsPanel',    label: 'Highlight Replay',         desc: 'Compact event highlights replayed in-browser using authentic character sprites.' },
  'contracts':     { sec: 'sec-progress', pane: 'rfContractsPanel',      label: 'Arcade Contracts',         desc: 'Dynamic 3-slot challenge board tied directly to real arcade game outcomes.' },
  'forms':         { sec: 'sec-progress', pane: 'rfFormsPanel',          label: 'Forms & Accessories',      desc: '6 Alternate Character Forms and complete 12-accessory inventory.' },
  'pixel':         { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Pixel Workshop',           desc: 'Upload, crop (2:1), dither, and transfer 128x64 monochrome art to LittleFS.' },
  'booth':         { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Photo Booth',              desc: 'Browser-only 512x320 PNG snapshot composer using live character assets.' },
  'music':         { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Music Studio',             desc: 'Built-in buzzer melodies and 24-note custom sequencer for GPIO3.' },
  'mail':          { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Mailbox',                  desc: 'Local Wi-Fi companion inbox stored in LittleFS (8 slots, zero cloud).' },
  'calendar':      { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Mini Calendar',            desc: 'Local event schedule with honest clock-sync status guarding.' },
  'knowledge':     { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Knowledge Cards',          desc: '24 offline PROGMEM facts across 6 curated categories.' },
  'qr':            { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'QR Pairing',               desc: 'Hardware-RNG 5-minute single-use pairing QR (never includes Wi-Fi credentials).' },
  'sequences':     { sec: 'sec-dj',       pane: 'p23CreativeHub',        label: 'Desk Command Sequences',   desc: 'Multi-step local routines enforcing strict HTTP 409 physical priority.' },
  'dj':            { sec: 'sec-dj',       pane: 'rfDjCore',              label: 'Lyrics DJ & Fun Tools',    desc: '8 built-in PROGMEM tracks, BPM presets, visual tools, and battery animation preview.' },
  'smartdesk':     { sec: 'sec-dj',       pane: 'deskPanel',             label: 'Smart Desk Mode',          desc: '4 configurable Desk Profiles and 6 valid BLE Consumer Control HID actions.' },
  'diagnostics':   { sec: 'sec-dj',       pane: 'diagPanel',             label: 'Hardware Diagnostics',     desc: 'Live ESP32-C3 hardware telemetry, safe GPIO/I2C self-tests, and bounded error log.' },
  'recovery':      { sec: 'sec-dj',       pane: 'diagPanel',             label: 'Recovery & Safe Mode',     desc: '4-state startup diagnostics and two-step confirmed safe config recovery.' },
  'backup':        { sec: 'sec-dj',       pane: 'backupPanel',           label: 'Save & Restore Center',    desc: 'Local versioned progression export/import with physical GPIO4 confirmation.' }
};

const RF_CREATIVE_MAP = {
  pixel: 'pixel', booth: 'booth', music: 'music', mail: 'mail',
  calendar: 'cal', knowledge: 'know', qr: 'pair', sequences: 'seq'
};

const RF_ALL_PANES = [
  'rfWorldCore','worldEventsPanel','p23DimensionsPanel','lifePanel','legacyPanel',
  'rfProgressCore','rfContractsPanel','rfFormsPanel','p23ConstellationPanel','p23TimelinePanel','p23HighlightsPanel',
  'rfDjCore','p23CreativeHub','deskPanel','diagPanel','backupPanel'
];

async function fetchEndpoint(key, url, onData, force = false){
  if (window.__MOCK_DATA__) return;
  const now = Date.now();
  if (!force && epTs[key] && (now - epTs[key]) < 3500) return;
  if (epInflight[key]) return epInflight[key];
  epInflight[key] = (async () => {
    try {
      const d = await fetchJson(url);
      epTs[key] = Date.now();
      if (onData) onData(d);
      return d;
    } catch (e) {
      if (key === 'status') {
        S.failStreak = (S.failStreak || 0) + 1;
        // Require 3 consecutive failed polls before marking Offline (eliminates false disconnect flashes!)
        if (S.failStreak >= 3) {
          S.online = false;
          $('connDot').className = 'brand-dot off';
          if ($('navConnDot')) $('navConnDot').className = 'brand-dot off';
          $('chipConn').textContent = 'Offline / Reconnecting';
          $('chipConn').className = 'chip bad';
          updatePreviewBanner();
        }
      }
      return null;
    } finally {
      delete epInflight[key];
    }
  })();
  return epInflight[key];
}

function parseHashRoute(){
  const raw = (location.hash || '').replace(/^#/, '').trim().toLowerCase();
  if (!raw || raw === 'device' || raw === 'sec-device') return { page: 'device', feat: null };
  if (raw === 'character' || raw === 'sec-character') return { page: 'character', feat: null };
  if (raw === 'animations' || raw === 'sec-animations') return { page: 'animations', feat: null };
  if (raw === 'arcade' || raw === 'sec-arcade') return { page: 'arcade', feat: null };
  if (raw === 'studio' || raw === 'sec-studio') return { page: 'studio', feat: null };
  if (raw === 'sec-world') return { page: 'features', feat: 'world' };
  if (raw === 'sec-progress') return { page: 'features', feat: 'progress' };
  if (raw === 'sec-dj') return { page: 'features', feat: 'dj' };
  if (raw === 'features') return { page: 'features', feat: null };
  if (raw.startsWith('features/')) {
    const sub = raw.slice(9);
    return { page: 'features', feat: RF_META[sub] ? sub : 'world' };
  }
  return { page: 'device', feat: null };
}

window.DB_ROUTER = {
  page: 'device',
  feature: 'world',
  _bound: false,
  _pollId: 0,
  fetchEndpoint,

  toggleMobileNav(forceState){
    const nav = $('appNav'), btn = $('navToggleBtn');
    if (!nav) return;
    const open = (typeof forceState === 'boolean') ? forceState : !nav.classList.contains('nav-open');
    nav.classList.toggle('nav-open', open);
    if (btn) btn.setAttribute('aria-expanded', open ? 'true' : 'false');
  },

  go(page, feat){
    if (!PAGE_META[page]) page = 'device';
    const nextHash = (page === 'features') ? ('#features/' + (feat && RF_META[feat] ? feat : this.feature)) : ('#' + page);
    this.toggleMobileNav(false);
    if (location.hash !== nextHash) {
      location.hash = nextHash; // Triggers single hashchange handler cleanly (browser Back/Forward!)
    } else {
      this._applyRoute(page, feat || this.feature, false);
    }
    return false;
  },

  goFeature(feat){
    if (!RF_META[feat]) feat = 'world';
    return this.go('features', feat);
  },

  _deactivateCurrent(){
    // Stop inactive page animations, observers, and temporary timers cleanly!
    stopAnimLoop();
    if (S.animObs) { S.animObs.disconnect(); S.animObs = null; }
    if (window.P23 && window.P23.stopHighlightAnim) window.P23.stopHighlightAnim();
    if (window.P23 && window.P23.stopPairTimers) window.P23.stopPairTimers();
    if (S.bakPollId && (!S.backup || S.backup.state !== 'AWAITING_CONFIRM')) {
      clearInterval(S.bakPollId); S.bakPollId = null;
    }
  },

  _showFeaturePane(feat){
    const m = RF_META[feat] || RF_META.world;
    this.feature = feat;
    ['sec-world','sec-progress','sec-dj'].forEach(sid => {
      const el = $(sid); if (el) el.classList.toggle('hidden', sid !== m.sec);
    });
    RF_ALL_PANES.forEach(pid => {
      const el = $(pid); if (el) el.classList.toggle('hidden', pid !== m.pane);
    });
    // Hardware Diagnostics vs Recovery & Safe Mode focused split inside #diagPanel
    if (m.pane === 'diagPanel') {
      const di = $('rfDiagInner'), rb = $('p23RecoveryBox');
      if (di) di.classList.toggle('hidden', feat === 'recovery');
      if (rb) {
        rb.classList.toggle('hidden', feat === 'diagnostics');
        rb.classList.toggle('rf-rec-solo', feat === 'recovery');
      }
    }
    // Hide redundant internal Creative Hub tab bar when navigated via Remaining Features sidebar
    const cTabs = $('p23StudioTabs');
    if (cTabs) cTabs.classList.toggle('hidden', !!RF_CREATIVE_MAP[feat]);

    if ($('rfActiveBadge')) $('rfActiveBadge').textContent = m.label;
    if ($('rfActiveDesc'))  $('rfActiveDesc').textContent = m.desc;
    if ($('rfMobileSelect')) $('rfMobileSelect').value = feat;
    document.querySelectorAll('#rfSidebar .rf-btn').forEach(b => b.classList.toggle('act', b.dataset.rf === feat));
  },

  async _loadActiveData(force = false){
    const pg = this.page, ft = this.feature;
    await fetchEndpoint('status', '/api/status', d => { applyStatus(d); if (pg === 'animations') updateAnimActiveCards(); }, force);

    if (pg === 'character') {
      if (!S.custom || force) await fetchEndpoint('cust', '/api/custom', d => { if (changedSig('cust', d) || force) applyCustom(d); }, force);
    } else if (pg === 'animations') {
      if (!S.custom) await fetchEndpoint('cust', '/api/custom', d => { applyCustom(d); }, false);
    } else if (pg === 'arcade') {
      if (S.arcadeTab === 'contracts') {
        if (window.P23) await window.P23.loadContracts('p23ContractsPanel');
      } else if (S.arcadeTab === 'ghost') {
        await fetchEndpoint('gh', '/api/ghost', d => { S.ghost = d; if (changedSig('gh', d) || force) renderArcade(); }, force);
      } else {
        await fetchEndpoint('arc', '/api/arcade', d => { if (changedSig('arc', d) || force) applyArcade(d); }, force);
        await fetchEndpoint('boss', '/api/boss', d => { S.boss = d; if (changedSig('boss', d) || force) renderArcade(); }, force);
      }
    } else if (pg === 'studio') {
      await fetchEndpoint('cust', '/api/custom', d => { if (changedSig('cust', d) || force) applyCustom(d); }, force);
      if (S.studioTab === 'forms' && window.P23) await window.P23.loadForms('studioContent');
    } else if (pg === 'features') {
      if (ft === 'world') {
        await fetchEndpoint('world', '/api/world', d => { S.world = d; if (changedSig('world', d) || force) renderPersonalityAndWorld(); }, force);
      } else if (ft === 'world-events') {
        await fetchEndpoint('wevt', '/api/world/events', d => { S.wevt = d; if (changedSig('wevt', d) || force) renderWorldEvents(); }, force);
      } else if (ft === 'dimensions') {
        if (window.P23) await window.P23.loadDimensions();
      } else if (ft === 'life') {
        await fetchEndpoint('life', '/api/life', d => { S.life = d; if (changedSig('life', d) || force) renderLife(); }, force);
      } else if (ft === 'legacy') {
        await fetchEndpoint('leg', '/api/legacy', d => { S.legacy = d; if (changedSig('leg', d) || force) renderLegacy(); }, force);
        await fetchEndpoint('evo', '/api/evolution', d => { S.evo = d; if (changedSig('evo', d) || force) renderLegacy(); }, force);
        if (window.P23) window.P23.renderLegacySummaryFrom(S.legacy);
      } else if (ft === 'progress') {
        await fetchEndpoint('prog', '/api/progression', d => { S.prog = d; if (changedSig('prog', d) || force) renderProgression(); }, force);
        await fetchEndpoint('evo', '/api/evolution', d => { S.evo = d; if (changedSig('evo', d) || force) renderAscension(); }, force);
        if (!S.boss) await fetchEndpoint('boss', '/api/boss', d => { S.boss = d; renderProgression(); }, false);
        if (!S.arcade) await fetchEndpoint('arc', '/api/arcade', d => { S.arcade = d; renderProgression(); }, false);
      } else if (ft === 'constellation') {
        if (window.P23) await window.P23.loadConstellation();
      } else if (ft === 'timeline') {
        if (window.P23) await window.P23.setTlFilter(0);
      } else if (ft === 'postcards') {
        if (window.P23) await window.P23.setTlFilter('cards');
      } else if (ft === 'highlights') {
        if (window.P23) await window.P23.loadHighlights();
      } else if (ft === 'contracts') {
        if (window.P23) await window.P23.loadContracts('rfContractsBody');
      } else if (ft === 'forms') {
        if (window.P23) await window.P23.loadForms('rfFormsBody');
      } else if (RF_CREATIVE_MAP[ft]) {
        if (window.P23) window.P23.setCreativeTab(RF_CREATIVE_MAP[ft]);
      } else if (ft === 'dj') {
        renderLyrics();
      } else if (ft === 'smartdesk') {
        await fetchEndpoint('desk', '/api/desk', d => { S.desk = d; if (changedSig('desk', d) || force) renderSmartDesk(); }, force);
      } else if (ft === 'diagnostics') {
        await fetchEndpoint('diag', '/api/diag', d => { S.diag = d; if (changedSig('diag', d) || force) renderDiagnostics(); }, force);
      } else if (ft === 'recovery') {
        if (window.P23) await window.P23.loadRecovery(false);
      } else if (ft === 'backup') {
        await fetchEndpoint('bak', '/api/backup/status', d => { S.backup = d; if (changedSig('bak', d) || force) renderBackup(); }, force);
      }
    }
  },

  _applyRoute(page, feat, fromHash){
    const prevPage = this.page, prevFeat = this.feature;
    if (prevPage !== page || prevFeat !== feat) this._deactivateCurrent();

    this.page = PAGE_META[page] ? page : 'device';
    if (this.page === 'features') this.feature = (feat && RF_META[feat]) ? feat : this.feature;

    // Show ONLY the active page container!
    Object.keys(PAGE_META).forEach(k => {
      const el = $(PAGE_META[k].id);
      if (el) el.classList.toggle('page-active', k === this.page);
    });

    // Update persistent top navigation highlights & document title
    document.querySelectorAll('#appNavLinks .app-nav-item').forEach(a => {
      const act = a.dataset.page === this.page;
      a.classList.toggle('act', act);
      if (act) a.setAttribute('aria-current', 'page'); else a.removeAttribute('aria-current');
    });
    const meta = PAGE_META[this.page];
    if ($('navMobileCur')) $('navMobileCur').textContent = (this.page === 'features' && RF_META[this.feature]) ? RF_META[this.feature].label : meta.label;
    document.title = (this.page === 'features' && RF_META[this.feature]) ? ('DeskBuddy — ' + RF_META[this.feature].label) : meta.title;
    this.toggleMobileNav(false);

    // Page-specific lazy initialization
    if (this.page === 'animations') {
      if (!animGalleryBuilt) {
        renderAnimTabs();
        renderAnimGallery();
        animGalleryBuilt = true;
      } else if (!S.animObs && typeof IntersectionObserver !== 'undefined') {
        S.animObs = new IntersectionObserver(entries => {
          entries.forEach(en => { const rec = en.target._ac; if (rec) rec.vis = en.isIntersecting; });
        }, { rootMargin: '80px' });
        document.querySelectorAll('#animGrid canvas').forEach(cv => { if (cv._ac) S.animObs.observe(cv); });
      }
      updateAnimActiveCards();
    } else if (this.page === 'arcade') {
      renderArcade();
    } else if (this.page === 'studio') {
      renderStudio();
    } else if (this.page === 'features') {
      this._showFeaturePane(this.feature);
    }

    ensureAnimLoop();
    if (!fromHash || prevPage !== this.page || prevFeat !== this.feature) window.scrollTo(0, 0);
    this._loadActiveData(false);
  },

  async refreshActive(force = true){
    if (pollBusy && !force) return;
    if (document.hidden && !force) return;
    // Never let background polling collide with active user commands!
    if (!force && (S.animApplying || _netQ.busy || (Date.now() - _netQ.lastUserMs) < 4000)) return;
    pollBusy = true;
    try {
      const pg = this.page, ft = this.feature;
      if (force) {
        // _loadActiveData(true) already fetches /api/status ONCE (fixes duplicate /api/status bug!)
        await this._loadActiveData(true);
      } else {
        await fetchEndpoint('status', '/api/status', d => { applyStatus(d); if (pg === 'animations') updateAnimActiveCards(); }, false);
        // Poll ONLY the active dynamic view (zero polling of inactive pages!)
        if (pg === 'arcade' && S.arcadeTab !== 'contracts' && S.arcadeTab !== 'ghost') {
          await fetchEndpoint('arc', '/api/arcade', d => { if (changedSig('arc', d)) applyArcade(d); }, true);
        } else if (pg === 'features' && ft === 'life') {
          await fetchEndpoint('life', '/api/life', d => { S.life = d; if (changedSig('life', d)) renderLife(); }, true);
        } else if (pg === 'features' && ft === 'world-events') {
          await fetchEndpoint('wevt', '/api/world/events', d => { S.wevt = d; if (changedSig('wevt', d)) renderWorldEvents(); }, true);
        } else if (pg === 'features' && ft === 'smartdesk') {
          await fetchEndpoint('desk', '/api/desk', d => { S.desk = d; if (changedSig('desk', d)) renderSmartDesk(); }, true);
        } else if (pg === 'features' && ft === 'diagnostics') {
          await fetchEndpoint('diag', '/api/diag', d => { S.diag = d; if (changedSig('diag', d)) renderDiagnostics(); }, true);
        } else if (pg === 'features' && ft === 'backup') {
          await fetchEndpoint('bak', '/api/backup/status', d => { S.backup = d; if (changedSig('bak', d)) renderBackup(); }, true);
        }
      }
    } finally {
      pollBusy = false;
    }
  },

  init(){
    if (this._bound) return;
    this._bound = true;
    // Bind top navigation links ONCE (prevents duplicate listeners on repeated navigation!)
    document.querySelectorAll('#appNavLinks .app-nav-item').forEach(a => {
      a.addEventListener('click', ev => {
        ev.preventDefault();
        this.go(a.dataset.page);
      });
    });
    window.addEventListener('hashchange', () => {
      const r = parseHashRoute();
      this._applyRoute(r.page, r.feat, true);
    });
    document.addEventListener('visibilitychange', () => {
      if (document.hidden) stopAnimLoop();
      else { ensureAnimLoop(); this.refreshActive(false); }
    });
    const initRoute = parseHashRoute();
    this._applyRoute(initRoute.page, initRoute.feat, true);
    if (!window.__MOCK_DATA__) {
      this._pollId = setInterval(() => this.refreshActive(false), 10000);
    }
  }
};

// Keep seqRefresh alias for existing cmd() / button callbacks (scoped strictly to active page!)
async function seqRefresh(all){ return window.DB_ROUTER.refreshActive(!!all); }

// ===== INITIALIZE COMPACT MULTI-PAGE UI (LAZY, ZERO BOOT STORM!) =====
renderPersonalityAndWorld();
renderProgression();
renderAscension();
renderWorldEvents();
renderLife();
renderLyrics();
renderSmartDesk();
renderDiagnostics();
renderBackup();

if (window.__MOCK_DATA__) {
  const m = window.__MOCK_DATA__;
  applyStatus(m.status); applyCustom(m.custom); applyArcade(m.arcade);
  S.boss = m.boss; S.world = m.world; S.prog = m.prog; S.legacy = m.legacy; S.ghost = m.ghost; S.backup = m.backup; S.evo = m.evo; S.life = m.life; S.wevt = m.wevt; S.desk = m.desk; S.diag = m.diag;
  renderArcade(); renderPersonalityAndWorld(); renderProgression(); renderAscension(); renderLegacy(); renderWorldEvents(); renderLife(); renderSmartDesk(); renderDiagnostics(); renderBackup();
}

window.DB_ROUTER.init();

})();
