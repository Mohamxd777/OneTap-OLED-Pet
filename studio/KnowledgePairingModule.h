#pragma once
#include <Arduino.h>
#include <esp_system.h>
#include <stdarg.h>
#include "KnowledgePairingTypes.h"

// ============================================================================
// studio/KnowledgePairingModule.h
// DeskBuddy Evolution Phase 22 (Parts E & F):
//   - Offline Knowledge Cards API (24 cards, 6 categories, anti-repeat ring)
//   - Device-Side QR Companion Pairing (ephemeral hardware-RNG token, 5-min TTL,
//     revocation, ZERO Wi-Fi passwords or permanent credentials ever exposed!)
// ============================================================================

namespace StudioMod {

class KnowledgePairingModule {
public:
  void begin() {
    Serial.printf("[KNOW/PAIR] Ready cards=%u cats=%u pairTtl=%lus\n",
                  (unsigned)KNOWLEDGE_CARD_COUNT, (unsigned)KCAT_COUNT,
                  (unsigned long)(PAIR_TOKEN_TTL_MS / 1000UL));
  }

  void service(uint32_t nowMs) {
    if (pair_.tokenActive && !isPairingTokenValidNow(pair_, nowMs)) {
      pair_.tokenActive = false;
      pair_.token[0]    = '\0';
    }
  }

  // --- Part E: Knowledge Cards ---
  uint8_t nextRandomCard(int8_t catFilter = -1) {
    uint32_t seed = esp_random() ^ micros();
    return pickRandomKnowledgeCard(kHist_, catFilter, seed);
  }

  int formatCardJson(char* buf, size_t cap, int32_t cardId) const {
    if (!isValidKnowledgeCard(cardId)) {
      return snprintf(buf, cap, "{\"ok\":false,\"err\":\"bad_card\",\"id\":%ld}", (long)cardId);
    }
    const KnowledgeCard& c = KNOWLEDGE_CARDS[cardId];
    return snprintf(buf, cap,
      "{\"ok\":true,\"id\":%u,\"cat\":%u,\"catName\":\"%s\",\"t\":\"%s\",\"f\":\"%s\",\"tot\":%u}",
      (unsigned)c.id, (unsigned)c.cat, knowledgeCatName((uint8_t)c.cat),
      c.title, c.fact, (unsigned)KNOWLEDGE_CARD_COUNT);
  }

  // --- Part F: QR Companion Pairing ---
  bool generateToken(uint32_t nowMs) {
    generatePairingTokenInState(pair_, esp_random(), esp_random() ^ micros(), nowMs);
    return true;
  }

  bool pairWithToken(const char* candidate, const char* label, uint32_t nowMs, uint32_t* outSid = nullptr) {
    return validateAndPairInState(pair_, candidate, label, nowMs, outSid);
  }

  void revoke(bool clearSessions) {
    revokePairingTokenInState(pair_, clearSessions);
  }

  const PairingState& pairingState() const { return pair_; }

  uint8_t activeSessionCount() const {
    uint8_t c = 0;
    for (uint8_t i = 0; i < PAIR_MAX_SESSIONS; i++) if (pair_.sessions[i].active) c++;
    return c;
  }

  int formatPairingJson(char* buf, size_t cap, const char* localIp, uint32_t nowMs) const {
    char qr[64] = "";
    bool valid = formatSafeQrPayload(pair_, localIp, nowMs, qr, sizeof(qr));
    uint32_t remSec = valid ? ((PAIR_TOKEN_TTL_MS - (uint32_t)(nowMs - pair_.tokenIssuedMs)) / 1000UL) : 0UL;
    return snprintf(buf, cap,
      "{\"active\":%s,\"ttlSec\":%lu,\"qr\":\"%s\",\"sess\":%u,\"maxSess\":%u,\"revoked\":%lu,\"credSafe\":true}",
      valid ? "true" : "false", (unsigned long)remSec, valid ? qr : "",
      (unsigned)activeSessionCount(), (unsigned)PAIR_MAX_SESSIONS,
      (unsigned long)pair_.revokedCount);
  }

private:
  KnowledgeHistory kHist_;
  PairingState     pair_;
};

} // namespace StudioMod
