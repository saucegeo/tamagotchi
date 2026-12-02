#ifndef TIME_SYNC_H
#define TIME_SYNC_H

// Tries each network in WifiConfig.h to get the date from the internet.
// statusFn (optional) is called with short messages for the boot screen.
// Returns true if the clock is now set.
bool syncClockOverWifi(void (*statusFn)(const char* msg));

// True once the clock holds a real date.
bool clockIsSet();

#endif
