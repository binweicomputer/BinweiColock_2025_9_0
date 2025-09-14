#ifndef LUNAR_CALENDAR_H
#define LUNAR_CALENDAR_H

#include <Arduino.h>

struct LunarDate {
    int year;
    int month;
    int day;
    bool isLeapMonth;
};

struct Festival {
    String name;
    bool isLunar;  // true表示农历节日，false表示公历节日
};

class LunarCalendar {
public:
    static LunarDate solarToLunar(int solarYear, int solarMonth, int solarDay);
    static String getLunarDateString(int solarYear, int solarMonth, int solarDay);
    static String getFestivalName(int month, int day, bool isLunar = false);
    static String getCurrentLunarDate();
    static String getCurrentFestival();
};

#endif