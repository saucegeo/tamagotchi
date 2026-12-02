#include "SpecialDays.h"

const SpecialDay specialDays[] = {
    {2, 14, "Valentine's", "Happy Valentine's Day! I love you! <3"},
    {2, 20, "Birthday", "Happy Birthday, my love! You're amazing!"},
    {6, 7, "Birthday", "It's my birthday! Thanks for being here!"},
    {12, 24, "Xmas Eve", "Tomorrow is Christmas! I'm so excited!"},
    {12, 25, "Christmas", "Merry Christmas, my love! <3"},
    {1, 1, "New Year", "Happy New Year! Another year together!"}
};

const int SPECIAL_DAY_COUNT = sizeof(specialDays) / sizeof(specialDays[0]);
int currentSpecialDay = -1;

int checkSpecialDay(int month, int day) {
    for (int i = 0; i < SPECIAL_DAY_COUNT; i++) {
        if (specialDays[i].month == month && specialDays[i].day == day) {
            return i;
        }
    }
    return -1;
}
