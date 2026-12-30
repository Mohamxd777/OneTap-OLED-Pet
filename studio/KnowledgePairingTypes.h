#pragma once
#include <stdint.h>
#include <stddef.h>
#include <string.h>

// ============================================================================
// studio/KnowledgePairingTypes.h
// DeskBuddy Evolution Phase 22 (Parts E & F):
//   - Part E: Offline Knowledge Cards (24 cards across 6 categories, anti-repeat)
//   - Part F: Secure Ephemeral QR Companion Pairing (ZERO Wi-Fi passwords!)
// ============================================================================

namespace StudioMod {

// --- Part E: Offline Knowledge Cards ---
enum KnowledgeCategory : uint8_t {
  KCAT_TECH    = 0,
  KCAT_SCIENCE = 1,
  KCAT_SPACE   = 2,
  KCAT_ENG     = 3,
  KCAT_NATURE  = 4,
  KCAT_GENERAL = 5,
  KCAT_COUNT   = 6
};

struct KnowledgeCard {
  uint8_t           id;
  KnowledgeCategory cat;
  const char*       title;
  const char*       fact;
};

static constexpr uint8_t KNOWLEDGE_CARD_COUNT = 24;
static constexpr uint8_t KNOWLEDGE_RECENT_CAP = 6;

static constexpr KnowledgeCard KNOWLEDGE_CARDS[KNOWLEDGE_CARD_COUNT] = {
  {  0, KCAT_TECH,    "RISC-V Core",    "ESP32-C3 runs an open-source 32-bit RISC-V CPU at 160 MHz." },
  {  1, KCAT_TECH,    "I2C Two-Wire",   "I2C shares clock and data lines across many chips via addresses." },
  {  2, KCAT_TECH,    "OLED Pixels",    "Each OLED pixel emits its own light, giving true zero-glow blacks." },
  {  3, KCAT_TECH,    "BLE Packets",    "BLE sends tiny burst packets to save power between intervals." },
  {  4, KCAT_SCIENCE, "Water Density",  "Ice floats because frozen water forms an open hexagonal crystal." },
  {  5, KCAT_SCIENCE, "Sound Speed",    "Sound travels roughly four times faster in water than in air." },
  {  6, KCAT_SCIENCE, "Absolute Zero",  "At 0 Kelvin (-273.15 C), thermal atomic motion hits its minimum." },
  {  7, KCAT_SCIENCE, "Light Year",     "One light-year is distance: about 9.46 trillion kilometers." },
  {  8, KCAT_SPACE,   "Neutron Stars",  "A teaspoon of neutron star matter weighs billions of metric tons." },
  {  9, KCAT_SPACE,   "Venus Rotation", "Venus spins backward so slowly that a day exceeds its year." },
  { 10, KCAT_SPACE,   "Olympus Mons",   "Mars's Olympus Mons rises nearly three times higher than Everest." },
  { 11, KCAT_SPACE,   "Voyager 1",      "Voyager 1 communicates across 24+ billion km with ~20 watts." },
  { 12, KCAT_ENG,     "Watchdogs",      "Hardware watchdog timers reset stalled embedded systems safely." },
  { 13, KCAT_ENG,     "Debouncing",     "Switch debounce filters millisecond contact chatter into one press." },
  { 14, KCAT_ENG,     "Wear Leveling",  "Flash filesystems spread writes across blocks to extend flash life." },
  { 15, KCAT_ENG,     "Checksums",      "CRC and FNV hashes detect corrupted storage before bad reads." },
  { 16, KCAT_NATURE,  "Octopus Hearts", "Octopuses have three hearts and copper-based blue blood." },
  { 17, KCAT_NATURE,  "Penguin Huddle", "Emperor penguins rotate huddle positions to share warmth in snow." },
  { 18, KCAT_NATURE,  "Honey Shelf",    "Sealed honey resists spoilage thanks to low water and acidity." },
  { 19, KCAT_NATURE,  "Tree Rings",     "Annual growth rings record past droughts, fires, and climate." },
  { 20, KCAT_GENERAL, "Pomodoro Rule",  "25-minute focus sprints paired with 5-minute breaks curb fatigue." },
  { 21, KCAT_GENERAL, "Morse Timing",   "A dash in Morse code lasts exactly three times as long as a dot." },
  { 22, KCAT_GENERAL, "Leap Years",     "Century years skip leap day unless divisible by 400 (like 2000)." },
  { 23, KCAT_GENERAL, "Chess Games",    "There are more possible chess games than atoms in the visible cosmos." }
};

struct KnowledgeHistory {
  uint8_t recent[KNOWLEDGE_RECENT_CAP] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
  uint8_t head = 0;
};

inline const char* knowledgeCatName(uint8_t c) {
  static const char* const NAMES[KCAT_COUNT] = {
    "Technology", "Science", "Space", "Engineering", "Nature", "General"
  };
  return (c < KCAT_COUNT) ? NAMES[c] : "General";
}

inline bool isValidKnowledgeCard(int32_t id) {
  return id >= 0 && id < (int32_t)KNOWLEDGE_CARD_COUNT;
}

inline bool wasCardSeenRecently(const KnowledgeHistory& h, uint8_t cardId) {
  for (uint8_t i = 0; i < KNOWLEDGE_RECENT_CAP; i++) {
    if (h.recent[i] == cardId) return true;
  }
  return false;
}

inline uint8_t pickRandomKnowledgeCard(KnowledgeHistory& h, int8_t catFilter, uint32_t rngSeed) {
  uint8_t pool[KNOWLEDGE_CARD_COUNT];
  uint8_t fresh[KNOWLEDGE_CARD_COUNT];
  uint8_t pCnt = 0, fCnt = 0;

  for (uint8_t i = 0; i < KNOWLEDGE_CARD_COUNT; i++) {
    if (catFilter >= 0 && (int8_t)KNOWLEDGE_CARDS[i].cat != catFilter) continue;
    pool[pCnt++] = i;
    if (!wasCardSeenRecently(h, i)) fresh[fCnt++] = i;
  }
  if (pCnt == 0) return 0xFF;

  uint8_t chosen = (fCnt > 0) ? fresh[rngSeed % fCnt] : pool[rngSeed % pCnt];
  h.recent[h.head] = chosen;
  h.head = (uint8_t)((h.head + 1U) % KNOWLEDGE_RECENT_CAP);
  return chosen;
}

// --- Part F: Secure Ephemeral QR Companion Pairing ---
static constexpr uint32_t PAIR_TOKEN_TTL_MS   = 300000UL; // 5-minute expiry
static constexpr uint8_t  PAIR_TOKEN_LEN      = 8;
static constexpr uint8_t  PAIR_MAX_SESSIONS   = 4;

struct PairingSession {
  bool     active    = false;
  uint32_t sessionId = 0;
  uint32_t pairedMs  = 0;
  char     label[16] = {};
};

struct PairingState {
  bool           tokenActive   = false;
  char           token[PAIR_TOKEN_LEN + 1] = {};
  uint32_t       tokenIssuedMs = 0;
  uint32_t       nextSessionId = 0;
  uint32_t       revokedCount  = 0;
  PairingSession sessions[PAIR_MAX_SESSIONS] = {};
};

inline void generatePairingTokenInState(PairingState& st, uint32_t rngA, uint32_t rngB, uint32_t nowMs) {
  static constexpr char ALPH[] = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"; // Ambiguity-free Crockford-like 32-char
  uint64_t bits = ((uint64_t)rngA << 32) | (uint64_t)rngB;
  for (uint8_t i = 0; i < PAIR_TOKEN_LEN; i++) {
    st.token[i] = ALPH[(bits >> (i * 5U)) & 0x1FU];
  }
  st.token[PAIR_TOKEN_LEN] = '\0';
  st.tokenActive   = true;
  st.tokenIssuedMs = nowMs;
}

inline bool isPairingTokenValidNow(const PairingState& st, uint32_t nowMs) {
  if (!st.tokenActive || st.token[0] == '\0') return false;
  return (uint32_t)(nowMs - st.tokenIssuedMs) < PAIR_TOKEN_TTL_MS;
}

inline bool validateAndPairInState(PairingState& st, const char* candidate, const char* label,
                                   uint32_t nowMs, uint32_t* outSessionId = nullptr) {
  if (outSessionId) *outSessionId = 0;
  if (!candidate || !isPairingTokenValidNow(st, nowMs)) {
    if (st.tokenActive && !isPairingTokenValidNow(st, nowMs)) {
      st.tokenActive = false;
      st.token[0]    = '\0';
    }
    return false;
  }
  // Constant-time-style comparison over fixed length
  uint8_t diff = 0;
  for (uint8_t i = 0; i < PAIR_TOKEN_LEN; i++) {
    if (candidate[i] == '\0') return false;
    diff |= (uint8_t)(candidate[i] ^ st.token[i]);
  }
  if (candidate[PAIR_TOKEN_LEN] != '\0' || diff != 0) return false;

  // Consume single-use pairing token immediately upon successful pairing!
  st.tokenActive = false;
  st.token[0]    = '\0';

  uint8_t slot = 0;
  bool foundFree = false;
  for (uint8_t i = 0; i < PAIR_MAX_SESSIONS; i++) {
    if (!st.sessions[i].active) { slot = i; foundFree = true; break; }
  }
  if (!foundFree) {
    // Evict oldest paired session
    uint32_t oldest = 0xFFFFFFFFUL;
    for (uint8_t i = 0; i < PAIR_MAX_SESSIONS; i++) {
      if (st.sessions[i].sessionId < oldest) { oldest = st.sessions[i].sessionId; slot = i; }
    }
  }
  st.sessions[slot].active    = true;
  st.sessions[slot].sessionId = ++st.nextSessionId;
  st.sessions[slot].pairedMs  = nowMs;
  strncpy(st.sessions[slot].label, (label && label[0]) ? label : "Browser", 15);
  st.sessions[slot].label[15] = '\0';
  if (outSessionId) *outSessionId = st.sessions[slot].sessionId;
  return true;
}

inline void revokePairingTokenInState(PairingState& st, bool clearSessions) {
  st.tokenActive = false;
  st.token[0]    = '\0';
  st.revokedCount++;
  if (clearSessions) {
    for (uint8_t i = 0; i < PAIR_MAX_SESSIONS; i++) st.sessions[i] = PairingSession{};
  }
}

// Formats safe QR pairing URL payload: NEVER includes Wi-Fi SSID/password or permanent secrets!
inline bool formatSafeQrPayload(const PairingState& st, const char* localIp,
                                uint32_t nowMs, char* out, size_t cap) {
  if (!out || cap < 32 || !isPairingTokenValidNow(st, nowMs)) return false;
  const char* host = (localIp && localIp[0]) ? localIp : "miniagent.local";
  int w = snprintf(out, cap, "http://%s/pair?t=%s", host, st.token);
  return (w > 0 && (size_t)w < cap);
}

} // namespace StudioMod
