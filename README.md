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
My Mood, Mood Diary, Catch, Jump, Fishing (Stardew-style), Fortune, Dance, Shake, Candle (blow on the mic), Love Meter, Music on/off.

## Mood diary
Once a day the pet asks how she feels:
1. Pick a mood from the color list (B: next, A: choose).
2. The pet answers, then offers to record a voice note (up to 30 s, A to stop).
3. **Mood Diary** shows the last 35 days as colored squares. A white dot means there is a voice note; press A to play it.

| Mood | Color |
|---|---|
| Happy | yellow |
| Loved | pink |
| Calm | green |
| Excited | orange |
| Tired | purple |
| Sad | blue |
| Anxious | teal |
| Angry | red |

Names, colors and the pet's replies are in `src/journal/Mood.cpp`.

Voice notes are saved as WAV files in flash (~4.8 MB, about 10 minutes in total).
When it fills up, the oldest voice notes are deleted (the moods are kept).

### Date and Wi-Fi
The StickS3 has no clock chip. Copy `src/content/WifiConfig.example.h` to
`src/content/WifiConfig.h` and add a Wi-Fi network: at startup the pet gets the
date, then turns Wi-Fi off. `WifiConfig.h` is git-ignored so the password stays private.
Without Wi-Fi, entries are labeled "Day 1, Day 2..." and a new day starts at every power-on
(or after 20 h on).

The first upload changes the partition table (bigger storage). The pet's saved stats are kept.

## Life
- Ages 1 year per 24 h the device is on: Baby -> Child -> Teen (age 3) -> Adult (age 6).
- Hunger drops a heart every 45 min, happiness every 60 min.
- 6 h at zero hearts, or 4 h sick without medicine, and the pet dies.
- Random love notes pop up when the pet is happy. Edit them in `src/content/LoveNotes.h`.
- Special days (birthday, Valentine's, Christmas...) are in `src/content/SpecialDays.cpp`. They need the RTC clock to be set.
