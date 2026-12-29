#pragma once
#include <stdint.h>

// ============================================================================
// secrets.example.h — SAFE TEMPLATE (NO REAL CREDENTIALS)
// Copy this file to "secrets.h" (which is excluded by .gitignore) and replace
// the placeholder SSIDs and passwords with your local Wi-Fi credentials.
// ============================================================================

static constexpr uint8_t SECRET_WIFI_COUNT = 2;
static const WiFiCred SECRET_WIFI_LIST[SECRET_WIFI_COUNT] = {
  {"YOUR_HOTSPOT_SSID", "YOUR_HOTSPOT_PASSWORD"}, // Priority 1: Primary hotspot
  {"YOUR_ROUTER_SSID",  "YOUR_ROUTER_PASSWORD"}   // Priority 2: Backup router
};
