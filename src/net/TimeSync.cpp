#include "TimeSync.h"
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>

#if __has_include("content/WifiConfig.h")
#include "content/WifiConfig.h"
#else
#include "content/WifiConfig.example.h"
#endif

bool clockIsSet() {
    return time(nullptr) > 1700000000;  // after Nov 2023
}

bool syncClockOverWifi(void (*statusFn)(const char* msg)) {
    if (clockIsSet()) return true;

    const int count = sizeof(WIFI_NETWORKS) / sizeof(WIFI_NETWORKS[0]);
    bool anyConfigured = false;
    for (int i = 0; i < count; i++) {
        if (WIFI_NETWORKS[i].ssid && WIFI_NETWORKS[i].ssid[0]) anyConfigured = true;
    }
    if (!anyConfigured) return false;

    WiFi.mode(WIFI_STA);
    bool ok = false;

    for (int i = 0; i < count && !ok; i++) {
        const WifiNetwork& net = WIFI_NETWORKS[i];
        if (!net.ssid || !net.ssid[0]) continue;

        if (statusFn) statusFn(net.ssid);
        WiFi.begin(net.ssid, net.password);

        unsigned long start = millis();
        while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) {
            delay(100);
        }
        if (WiFi.status() != WL_CONNECTED) {
            WiFi.disconnect();
            continue;
        }

        if (statusFn) statusFn("Getting the date...");
        configTzTime(TIMEZONE, "pool.ntp.org", "time.google.com");
        struct tm info;
        ok = getLocalTime(&info, 6000) && clockIsSet();
    }

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);  // save battery, the clock keeps running
    return ok;
}
