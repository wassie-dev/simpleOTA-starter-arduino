#include <WiFi.h>
#include <simpleota.h>
#include "secrets.h"

#define FIRMWARE_VERSION "1.0.0"

#if !(defined(CONFIG_IDF_TARGET_ESP32) || defined(CONFIG_IDF_TARGET_ESP32S2) || \
      defined(CONFIG_IDF_TARGET_ESP32S3) || defined(CONFIG_IDF_TARGET_ESP32C3) || \
      defined(CONFIG_IDF_TARGET_ESP32C6))
#error "This chip is not supported. This starter supports esp32, esp32s2, esp32s3, esp32c3, and esp32c6."
#endif

static const uint32_t CHECK_INTERVAL_MS = 3600UL * 1000UL;
static const uint32_t TRIAL_RETRY_MS = 10UL * 1000UL;

static void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    Serial.print("[app] Wi-Fi connecting");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print('.');
    }
    Serial.printf("\n[app] Wi-Fi connected: %s\n", WiFi.localIP().toString().c_str());
}

void setup() {
    Serial.begin(115200);
    Serial.println(FIRMWARE_VERSION);
    delay(200);

    // Init starts the confirm timeout, so it comes before the Wi-Fi wait.
    simpleota_config_t cfg = {};
    cfg.token = SOTA_TOKEN;
    cfg.version_label = FIRMWARE_VERSION;
    if (simpleota_init(&cfg) != ESP_OK) {
        Serial.println("[app] SimpleOTA did not start; see the log above");
    }

    connectWiFi();
}

void loop() {
    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    }

    bool update = false;
    bool checkedIn = simpleota_check(&update) == ESP_OK;

    // A new image rolls back unless it is confirmed within the confirm timeout.
    if (simpleota_is_trial_boot()) {
        if (checkedIn) {
            simpleota_confirm();
        }
        delay(TRIAL_RETRY_MS);
        return;
    }

    if (checkedIn && update) {
        simpleota_result_t r = simpleota_apply();
        if (r != SIMPLEOTA_OK) {
            Serial.println("[app] OTA failed, continuing");
        }
    }

    delay(CHECK_INTERVAL_MS);
}
