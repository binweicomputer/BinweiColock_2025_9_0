#pragma once
#include <Arduino.h>

#include <ezTime.h>
#include <WiFi.h>

class DateTime_ {
private:
  DateTime_() = default;  // 显式声明默认构造函数
  DateTime_(const DateTime_&) = delete;  // 保留删除拷贝构造函数

  Timezone myTZ;
  bool use24hFormat = true;

public:
  static DateTime_& getInstance();

  void begin(const char *timeZone, bool use24format, const char *ntpServer, const char *posixTZ);
  String getFormattedTime();
  String getFormattedTime(const char* format);

  char *getHour(const char *format);
  char *getMinute(const char *format);
  int getHour();
  int getMinute();
  int getSecond();
  long getMilliseconds();

  int getDay();
  int getMonth();
  int getYear();
  int getWeekday();

  bool isAM();
  bool is24hFormat();
};


// 声明全局变量
extern DateTime_& date_time;