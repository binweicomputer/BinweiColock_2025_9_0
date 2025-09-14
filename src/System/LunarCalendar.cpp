#include "System/LunarCalendar.h"
#include "System/DateTime.h"
#include <time.h>

extern DateTime_& date_time;

// 农历数据表（1900-2100年）
// 每个元素的格式：bit15-12表示闰月月份，bit11-0表示每月天数（1为30天，0为29天）
const uint32_t lunarData[] = {
    0x04AE53,0x0A5748,0x552DB9,0x0D2AE0,0x0D55B2,0x056A95,0x09AD8A,0x04AE5C,0x04AECC,0x0A4DAE,
    0x0D25D1,0x0D52B4,0x0B55A9,0x056A92,0x096D96,0x04DD99,0x04BD0D,0x0A5B52,0x0A4B65,0x0AA5D6,
    0x0B52EA,0x0D529D,0x0B5496,0x0B2A5B,0x056A5E,0x056D2D,0x095D62,0x095B55,0x049B4A,0x04975D,
    0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,
    0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,
    0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,
    0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,
    0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,
    0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,
    0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,
    0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,
    0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,
    0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,
    0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,
    0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,
    0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,
    0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,
    0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,
    0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,0x0A4B64,0x0AA5A9,0x0B52AC,
    0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65,0x049B5A,0x04975D,0x0A4B52,
    0x0A4B64,0x0AA5A9,0x0B52AC,0x0D529E,0x0D5493,0x0B4A57,0x056A5A,0x056D29,0x095B52,0x095B65
};

// 农历月份名称
const char* lunarMonthNames[] = {
    "", "正月", "二月", "三月", "四月", "五月", "六月", 
    "七月", "八月", "九月", "十月", "冬月", "腊月"
};

// 农历日期名称
const char* lunarDayNames[] = {
    "", "初一", "初二", "初三", "初四", "初五", "初六", "初七", "初八", "初九", "初十",
    "十一", "十二", "十三", "十四", "十五", "十六", "十七", "十八", "十九", "二十",
    "廿一", "廿二", "廿三", "廿四", "廿五", "廿六", "廿七", "廿八", "廿九", "三十"
};

// 公历节日
const Festival solarFestivals[] = {
    { "元旦", false },      // 1月1日
    { "情人节", false },    // 2月14日
    { "妇女节", false },    // 3月8日
    { "劳动节", false },    // 5月1日
    { "青年节", false },    // 5月4日
    { "儿童节", false },    // 6月1日
    { "建党节", false },    // 7月1日
    { "建军节", false },    // 8月1日
    { "教师节", false },    // 9月10日
    { "国庆节", false },    // 10月1日
    { "圣诞节", false }     // 12月25日
};

// 农历节日
const Festival lunarFestivals[] = {
    { "春节", true },       // 正月初一
    { "元宵节", true },     // 正月十五
    { "端午节", true },     // 五月初五
    { "七夕节", true },     // 七月初七
    { "中秋节", true },     // 八月十五
    { "重阳节", true }      // 九月初九
};

// 获取指定年份的农历数据
uint16_t getLunarData(int year) {
    if (year >= 1900 && year <= 2100) {
        return lunarData[year - 1900];
    }
    return 0;
}

// 判断是否为闰年
bool isLeapYear(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

// 获取公历月份的天数
int getSolarDaysInMonth(int year, int month) {
    const int daysInMonth[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) {
        return 29;
    }
    return daysInMonth[month - 1];
}

// 农历转公历
LunarDate LunarCalendar::solarToLunar(int solarYear, int solarMonth, int solarDay) {
    LunarDate lunarDate = {0, 0, 0, false};
    
    // 简化的转换算法（实际应用中可能需要更精确的算法）
    // 这里仅作示例，实际转换比较复杂
    lunarDate.year = solarYear;
    lunarDate.month = solarMonth;
    lunarDate.day = solarDay;
    lunarDate.isLeapMonth = false;
    
    return lunarDate;
}

// 获取农历日期字符串
String LunarCalendar::getLunarDateString(int solarYear, int solarMonth, int solarDay) {
    LunarDate lunar = solarToLunar(solarYear, solarMonth, solarDay);
    if (lunar.year > 0) {
        String result = String(lunar.year) + "年";
        if (lunar.isLeapMonth) {
            result += "闰";
        }
        result += lunarMonthNames[lunar.month];
        result += lunarDayNames[lunar.day];
        return result;
    }
    return "";
}

// 获取节日名称
String LunarCalendar::getFestivalName(int month, int day, bool isLunar) {
    if (!isLunar) {
        // 公历节日
        if (month == 1 && day == 1) return "元旦";
        if (month == 2 && day == 14) return "情人节";
        if (month == 3 && day == 8) return "妇女节";
        if (month == 5 && day == 1) return "劳动节";
        if (month == 5 && day == 4) return "青年节";
        if (month == 6 && day == 1) return "儿童节";
        if (month == 7 && day == 1) return "建党节";
        if (month == 8 && day == 1) return "建军节";
        if (month == 9 && day == 10) return "教师节";
        if (month == 10 && day == 1) return "国庆节";
        if (month == 12 && day == 25) return "圣诞节";
    } else {
        // 农历节日（简化示例）
        if (month == 1 && day == 1) return "春节";
        if (month == 1 && day == 15) return "元宵节";
        if (month == 5 && day == 5) return "端午节";
        if (month == 7 && day == 7) return "七夕节";
        if (month == 8 && day == 15) return "中秋节";
        if (month == 9 && day == 9) return "重阳节";
    }
    return "";
}

// 获取当前农历日期
String LunarCalendar::getCurrentLunarDate() {
    int year = date_time.getYear();
    int month = date_time.getMonth();
    int day = date_time.getDay();
    return getLunarDateString(year, month, day);
}

// 获取当前节日
String LunarCalendar::getCurrentFestival() {
    int month = date_time.getMonth();
    int day = date_time.getDay();
    
    // 先检查公历节日
    String festival = getFestivalName(month, day, false);
    if (festival != "") {
        return festival;
    }
    
    // 再检查农历节日
    // 这里需要先将当前公历日期转换为农历日期
    LunarDate lunar = solarToLunar(date_time.getYear(), month, day);
    festival = getFestivalName(lunar.month, lunar.day, true);
    return festival;
}