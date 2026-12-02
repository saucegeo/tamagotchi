# Tamagotchi

A virtual pet for the M5StickS3 (PlatformIO, M5Unified).

## Controls

| Screen | A | B |
|---|---|---|
| Home | Play menu | Care menu |
| Menus | Select | Next (hold B to go back) |

- **Lay it flat** for a minute and the pet falls asleep (stats don't drop while it sleeps). Pick it up to wake it.
- **Tilt it** to go stargazing.
- **Shake it** in the SHAKE game to clean the room (also cleans poop).

## Care menu
Meal, Snack, Medicine, Clean (poop), Back. Too much poop makes the pet sick, so clean it up.

## Play menu
Catch, Jump, Fishing (Stardew-style), Fortune, Dance, Shake, Candle (blow on the mic), Love Meter, Music on/off.

## Life
- Ages 1 year per 24 h the device is on: Baby -> Child -> Teen (age 3) -> Adult (age 6).
- Hunger drops a heart every 45 min, happiness every 60 min.
- 6 h at zero hearts, or 4 h sick without medicine, and the pet dies.
- Random love notes pop up when the pet is happy. Edit them in `src/content/LoveNotes.h`.
- Special days (birthday, Valentine's, Christmas...) are in `src/content/SpecialDays.cpp`. They need the RTC clock to be set.
