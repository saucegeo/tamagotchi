#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H

// Copy this file to WifiConfig.h (same folder) and fill in your networks.
// WifiConfig.h is in .gitignore so passwords never end up on GitHub.
//
// The StickS3 has no clock chip. At startup it connects to Wi-Fi for a few
// seconds to get the date, then turns Wi-Fi off to save battery.
// Without Wi-Fi it still works: days are counted instead of dated.

struct WifiNetwork {
    const char* ssid;
    const char* password;
};

inline const WifiNetwork WIFI_NETWORKS[] = {
    {"", ""},   // e.g. {"HerWifi", "password"}
    {"", ""},   // e.g. your place or your phone hotspot
};

// Montreal time zone (handles daylight saving automatically)
#define TIMEZONE "EST5EDT,M3.2.0,M11.1.0"

#endif
